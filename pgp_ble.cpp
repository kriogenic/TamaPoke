// Pokemon GO Plus over BLE with the NimBLE host API (the Arduino core ships
// NimBLE, not Bluedroid). Replaces pgpemu's pgp_bluetooth.c, pgp_gap.c,
// pgp_gatts.c and pgp_autobutton.c (BSD licence, see CREDITS.md).
//
// Threads: the GATT/GAP callbacks run in the NimBLE host task, button presses
// in the esp_timer task; loop() only reads the event queue and the counters.
//
// Works with the cores' two NimBLE builds: 3.3.x (legacy advertising) and 4.x
// (CONFIG_BT_NIMBLE_EXT_ADV=y, where the legacy ble_gap_adv_* calls only return
// BLE_HS_ENOTSUP and the board would never advertise).
#include "pgp_ble.h"

#include <Arduino.h>
#include <esp_mac.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <string.h>

#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

extern "C" void ble_store_config_init(void);

// The core frees the BLE controller memory at boot unless something says BLE
// is used (esp32-hal-bt.c: weak bleInUse). Without this nimble_port_init fails.
extern "C" bool bleInUse(void) { return true; }

// advertising as pgpemu (pgp_gatts.c): flags, complete name, service data. The
// name is the one the secrets.csv icon column picks (pgpIconName); the app
// shows a different icon for each. Built in pgpBleStart.
static const uint8_t ADV_HEAD[] = {0x02, 0x01, 0x06};                              // flags
static const uint8_t ADV_TAIL[] = {0x06, 0x20, 0x62, 0x04, 0xC5, 0x21, 0x00};    // service data
static uint8_t ADV_DATA[31];
static uint8_t gAdvLen = 0;
static const uint8_t SCAN_RSP[] = {0x02, 0x01, 0x06, 0x02, 0x0a, 0xeb, 0x03, 0x03, 0xFF, 0x00};

static void buildAdv(uint8_t icon) {
  const char *name = pgpIconName(icon);
  size_t n = strlen(name);
  const size_t room = sizeof(ADV_DATA) - sizeof(ADV_HEAD) - sizeof(ADV_TAIL) - 2;
  if (n > room) n = room;  // the table's names all fit; never overflow anyway
  uint8_t *p = ADV_DATA;
  memcpy(p, ADV_HEAD, sizeof(ADV_HEAD));
  p += sizeof(ADV_HEAD);
  *p++ = (uint8_t)(n + 1);
  *p++ = 0x09;  // complete local name
  memcpy(p, name, n);
  p += n;
  memcpy(p, ADV_TAIL, sizeof(ADV_TAIL));
  p += sizeof(ADV_TAIL);
  gAdvLen = (uint8_t)(p - ADV_DATA);
}

// 128-bit UUIDs, little-endian (as stored by NimBLE and pgpemu)
#define PGP_LED_UUID(last) {last, 0x9a, 0x93, 0xb9, 0xb5, 0x82, 0x4c, 0x5c, 0xa3, 0x63, 0xcb, 0x67, 0x62, 0x04, 0xc5, 0x21}
#define PGP_CERT_UUID(first) {first, 0x8e, 0x0d, 0xef, 0x8e, 0x8b, 0x7f, 0xab, 0x33, 0x44, 0x89, 0x5b, 0x09, 0x77, 0xe8, 0xbb}
static const uint8_t UUID_LED_SVC[16] = PGP_LED_UUID(0xeb);
static const uint8_t UUID_LED[16] = PGP_LED_UUID(0xec);
static const uint8_t UUID_BUTTON[16] = PGP_LED_UUID(0xed);
static const uint8_t UUID_UNKNOWN[16] = PGP_LED_UUID(0xee);
static const uint8_t UUID_UPDATE[16] = PGP_LED_UUID(0xef);
static const uint8_t UUID_FW[16] = PGP_LED_UUID(0xf0);
static const uint8_t UUID_CERT_SVC[16] = PGP_CERT_UUID(0x37);
static const uint8_t UUID_C2S[16] = PGP_CERT_UUID(0x38);
static const uint8_t UUID_CMDS[16] = PGP_CERT_UUID(0x39);
static const uint8_t UUID_S2C[16] = PGP_CERT_UUID(0x3a);

enum Chr : intptr_t { CH_BAT, CH_LED, CH_BUTTON, CH_UNKNOWN, CH_UPDATE, CH_FW, CH_C2S, CH_CMDS, CH_S2C };

static ble_uuid16_t uBatSvc, uBatLvl;
static ble_uuid128_t uLedSvc, uLed, uButton, uUnknown, uUpdate, uFw, uCertSvc, uC2S, uCmds, uS2C;
static ble_gatt_chr_def chrBat[2], chrLed[6], chrCert[4];
static ble_gatt_svc_def svcs[4];
static uint16_t hBat, hLed, hButton, hUnknown, hUpdate, hFw, hC2S, hCmds, hS2C;

static PgpSecrets gSec;
static PgpClients gClients;
static QueueHandle_t gQueue = nullptr;
static esp_timer_handle_t gPressTimer[PGP_MAX_CONN] = {};
static volatile uint16_t gPressConn[PGP_MAX_CONN];
static volatile bool gRunning = false;
static volatile bool gSynced = false;
static volatile bool gCatch = true, gSpin = true;
static uint8_t gTarget = 1;
static uint8_t gAddr[6];  // MSB first

static int gapEvent(ble_gap_event *event, void *arg);

static void push(PgpEvent ev, uint8_t shakes, uint16_t conn) {
  if (!gQueue) return;
  PgpBleEvent e = {ev, shakes, conn};
  xQueueSend(gQueue, &e, 0);  // full: drop (loop() drains every frame)
}

static void u16(ble_uuid16_t &u, uint16_t v) {
  memset(&u, 0, sizeof(u));
  u.u.type = BLE_UUID_TYPE_16;
  u.value = v;
}

static void u128(ble_uuid128_t &u, const uint8_t v[16]) {
  memset(&u, 0, sizeof(u));
  u.u.type = BLE_UUID_TYPE_128;
  memcpy(u.value, v, 16);
}

static int access(uint16_t conn, uint16_t attr, ble_gatt_access_ctxt *ctxt, void *arg);

static void chr(ble_gatt_chr_def &c, const ble_uuid_t *uuid, Chr which, ble_gatt_chr_flags flags,
                uint16_t *handle) {
  memset(&c, 0, sizeof(c));
  c.uuid = uuid;
  c.access_cb = access;
  c.arg = (void *)which;
  c.flags = flags;
  c.val_handle = handle;
}

static void buildServices() {
  u16(uBatSvc, 0x180f);
  u16(uBatLvl, 0x2a19);
  u128(uLedSvc, UUID_LED_SVC);
  u128(uLed, UUID_LED);
  u128(uButton, UUID_BUTTON);
  u128(uUnknown, UUID_UNKNOWN);
  u128(uUpdate, UUID_UPDATE);
  u128(uFw, UUID_FW);
  u128(uCertSvc, UUID_CERT_SVC);
  u128(uC2S, UUID_C2S);
  u128(uCmds, UUID_CMDS);
  u128(uS2C, UUID_S2C);

  // NOTIFY makes NimBLE add the CCCD; the zeroed last entry ends each list
  chr(chrBat[0], &uBatLvl.u, CH_BAT, BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY, &hBat);
  memset(&chrBat[1], 0, sizeof(chrBat[1]));

  chr(chrLed[0], &uLed.u, CH_LED, BLE_GATT_CHR_F_WRITE, &hLed);
  chr(chrLed[1], &uButton.u, CH_BUTTON, BLE_GATT_CHR_F_NOTIFY, &hButton);
  chr(chrLed[2], &uUnknown.u, CH_UNKNOWN, BLE_GATT_CHR_F_WRITE, &hUnknown);
  chr(chrLed[3], &uUpdate.u, CH_UPDATE, BLE_GATT_CHR_F_WRITE, &hUpdate);
  chr(chrLed[4], &uFw.u, CH_FW, BLE_GATT_CHR_F_READ, &hFw);
  memset(&chrLed[5], 0, sizeof(chrLed[5]));

  chr(chrCert[0], &uC2S.u, CH_C2S, BLE_GATT_CHR_F_WRITE, &hC2S);
  chr(chrCert[1], &uCmds.u, CH_CMDS, BLE_GATT_CHR_F_NOTIFY, &hCmds);
  chr(chrCert[2], &uS2C.u, CH_S2C, BLE_GATT_CHR_F_READ, &hS2C);
  memset(&chrCert[3], 0, sizeof(chrCert[3]));

  memset(svcs, 0, sizeof(svcs));
  svcs[0].type = BLE_GATT_SVC_TYPE_PRIMARY;
  svcs[0].uuid = &uBatSvc.u;
  svcs[0].characteristics = chrBat;
  svcs[1].type = BLE_GATT_SVC_TYPE_PRIMARY;
  svcs[1].uuid = &uLedSvc.u;
  svcs[1].characteristics = chrLed;
  svcs[2].type = BLE_GATT_SVC_TYPE_PRIMARY;
  svcs[2].uuid = &uCertSvc.u;
  svcs[2].characteristics = chrCert;
}

static void notify(uint16_t conn, uint16_t handle, const uint8_t *data, uint16_t len) {
  os_mbuf *om = ble_hs_mbuf_from_flat(data, len);
  if (om) ble_gatts_notify_custom(conn, handle, om);
}

#if MYNEWT_VAL(BLE_EXT_ADV)
// extended-advertising build: instance 0 sends the same legacy ADV_IND as pgpemu
#define PGP_ADV_INST 0
static bool advActive() { return ble_gap_ext_adv_active(PGP_ADV_INST); }
static void advStop() { ble_gap_ext_adv_stop(PGP_ADV_INST); }

static int advStart() {
  ble_gap_ext_adv_params p;
  memset(&p, 0, sizeof(p));
  p.connectable = 1;
  p.scannable = 1;
  p.legacy_pdu = 1;
  p.own_addr_type = BLE_OWN_ADDR_PUBLIC;
  p.primary_phy = BLE_HCI_LE_PHY_1M;
  p.secondary_phy = BLE_HCI_LE_PHY_1M;
  p.itvl_min = 0x20;
  p.itvl_max = 0x40;
  p.tx_power = 127;  // no preference
  int rc = ble_gap_ext_adv_configure(PGP_ADV_INST, &p, nullptr, gapEvent, nullptr);
  if (rc) return rc;
  os_mbuf *adv = ble_hs_mbuf_from_flat(ADV_DATA, gAdvLen);
  if (!adv) return BLE_HS_ENOMEM;
  rc = ble_gap_ext_adv_set_data(PGP_ADV_INST, adv);
  if (rc) return rc;
  os_mbuf *rsp = ble_hs_mbuf_from_flat(SCAN_RSP, sizeof(SCAN_RSP));
  if (!rsp) return BLE_HS_ENOMEM;
  rc = ble_gap_ext_adv_rsp_set_data(PGP_ADV_INST, rsp);
  if (rc) return rc;
  return ble_gap_ext_adv_start(PGP_ADV_INST, 0, 0);
}
#else
static bool advActive() { return ble_gap_adv_active(); }
static void advStop() { ble_gap_adv_stop(); }

static int advStart() {
  ble_gap_adv_set_data(ADV_DATA, gAdvLen);
  ble_gap_adv_rsp_set_data(SCAN_RSP, sizeof(SCAN_RSP));
  ble_gap_adv_params p;
  memset(&p, 0, sizeof(p));
  p.conn_mode = BLE_GAP_CONN_MODE_UND;
  p.disc_mode = BLE_GAP_DISC_MODE_GEN;
  p.itvl_min = 0x20;
  p.itvl_max = 0x40;
  return ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC, nullptr, BLE_HS_FOREVER, &p, gapEvent, nullptr);
}
#endif

static volatile int gAdvErr = 0;  // last advertising error (0 = fine), for PGO STATUS

static void advertiseIfNeeded() {
  if (!gRunning || !gSynced) return;
  if (gClients.done() >= gTarget || gClients.used() >= PGP_MAX_CONN) return;
  if (advActive()) return;
  int rc = advStart();
  if (rc == BLE_HS_EALREADY) rc = 0;
  gAdvErr = rc;
  if (rc) log_e("pgp: adv start rc=%d", rc);
}

// ---- button presses --------------------------------------------------------
static void pressTimer(void *arg) {
  int slot = (int)(intptr_t)arg;
  if (!gRunning) return;
  uint8_t data[2];
  pgpButtonPattern(esp_random(), esp_random(), data);
  notify(gPressConn[slot], hButton, data, 2);
}

static void schedulePress(uint16_t conn, uint32_t patternMs) {
  int32_t delay = pgpPressDelay(esp_random(), patternMs);
  if (delay < 0) return;
  for (int i = 0; i < PGP_MAX_CONN; i++) {
    if (&gClients.c[i] == gClients.find(conn)) {
      gPressConn[i] = conn;
      esp_timer_stop(gPressTimer[i]);  // a newer pattern replaces a pending press
      esp_timer_start_once(gPressTimer[i], (uint64_t)delay * 1000);
      return;
    }
  }
}

// ---- GATT access -------------------------------------------------------------
static const uint8_t ZEROS[100] = {0};

static int access(uint16_t conn, uint16_t attr, ble_gatt_access_ctxt *ctxt, void *arg) {
  Chr which = (Chr)(intptr_t)arg;
  if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
    int rc = 0;
    if (which == CH_BAT) {
      uint8_t lvl = 0x60;
      rc = os_mbuf_append(ctxt->om, &lvl, 1);
    } else if (which == CH_S2C) {
      PgpClient *c = gClients.find(conn);
      if (c && c->certLen) rc = os_mbuf_append(ctxt->om, c->cert, c->certLen);
    } else {
      rc = os_mbuf_append(ctxt->om, ZEROS, which == CH_BUTTON ? 2 : sizeof(ZEROS));
    }
    return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
  }
  if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return 0;

  static uint8_t buf[512];  // static: only the host task writes here, and its stack is small
  uint16_t len = 0;
  if (ble_hs_mbuf_to_flat(ctxt->om, buf, sizeof(buf), &len) != 0) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;

  if (which == CH_C2S) {
    PgpClient *c = gClients.find(conn);
    if (!c) return 0;
    PgpHsOut o = pgpHsWrite(*c, buf, len);
    if (o.notify) notify(conn, hCmds, o.notifyData, 4);
    if (o.done) {
      push(PGP_EV_CONNECTED, 0, conn);
      advertiseIfNeeded();
    }
  } else if (which == CH_LED) {
    PgpDecision d = pgpDecodeLed(buf, len, gCatch, gSpin);
    if (d.ev != PGP_EV_NONE && d.ev != PGP_EV_LEDS_OFF) push(d.ev, d.shakes, conn);
    if (d.press) schedulePress(conn, d.patternMs);
  }
  return 0;
}

// ---- GAP -------------------------------------------------------------------
static int gapEvent(ble_gap_event *event, void *arg) {
  switch (event->type) {
    case BLE_GAP_EVENT_CONNECT: {
      uint16_t conn = event->connect.conn_handle;
      if (event->connect.status != 0) {
        advertiseIfNeeded();
        break;
      }
      if (!gClients.findOrAdd(conn)) {
        ble_gap_terminate(conn, BLE_ERR_CONN_LIMIT);
        break;
      }
      ble_gap_upd_params up;
      memset(&up, 0, sizeof(up));
      up.itvl_min = 0x10;  // 20 ms
      up.itvl_max = 0x20;  // 40 ms
      up.latency = 0;
      up.supervision_timeout = 400;  // 4 s
      ble_gap_update_params(conn, &up);
      ble_gap_security_initiate(conn);
      log_i("pgp: phone connected, conn=%u", conn);
      break;
    }
    case BLE_GAP_EVENT_DISCONNECT: {
      uint16_t conn = event->disconnect.conn.conn_handle;
      PgpClient *c = gClients.find(conn);
      bool wasDone = c && c->state == PGP_HS_DONE;
      for (int i = 0; i < PGP_MAX_CONN; i++)
        if (c == &gClients.c[i]) esp_timer_stop(gPressTimer[i]);
      gClients.drop(conn);
      if (wasDone) push(PGP_EV_DISCONNECTED, 0, conn);
      log_i("pgp: phone gone, conn=%u reason=%d", conn, event->disconnect.reason);
      advertiseIfNeeded();
      break;
    }
    case BLE_GAP_EVENT_ADV_COMPLETE:
      advertiseIfNeeded();
      break;
    case BLE_GAP_EVENT_SUBSCRIBE:
      if (event->subscribe.attr_handle == hCmds) {
        PgpClient *c = gClients.findOrAdd(event->subscribe.conn_handle);
        if (c) {
          PgpHsOut o = pgpHsSubscribe(*c, event->subscribe.cur_notify, gSec);
          if (o.notify) notify(c->conn, hCmds, o.notifyData, 4);
        }
      }
      break;
    case BLE_GAP_EVENT_REPEAT_PAIRING: {
      // the phone forgot us: drop the old bond and pair again
      ble_gap_conn_desc desc;
      if (ble_gap_conn_find(event->repeat_pairing.conn_handle, &desc) == 0)
        ble_store_util_delete_peer(&desc.peer_id_addr);
      return BLE_GAP_REPEAT_PAIRING_RETRY;
    }
    default:
      break;
  }
  return 0;
}

// ---- host ------------------------------------------------------------------
static void onSync() {
  ble_hs_util_ensure_addr(0);
  uint8_t le[6];
  if (ble_hs_id_copy_addr(BLE_ADDR_PUBLIC, le, nullptr) == 0)
    for (int i = 0; i < 6; i++) gAddr[i] = le[5 - i];
  if (memcmp(gAddr, gSec.mac, 6) != 0)
    log_e("pgp: BT address %02x:%02x:%02x:%02x:%02x:%02x is not the clone's", gAddr[0], gAddr[1],
          gAddr[2], gAddr[3], gAddr[4], gAddr[5]);
  ble_svc_gap_device_name_set(pgpIconName(gSec.icon));
  gSynced = true;
  advertiseIfNeeded();
}

static void onReset(int reason) {
  gSynced = false;
  log_w("pgp: host reset, reason=%d", reason);
}

// Our own host task instead of nimble_port_freertos_init(): that one takes its
// stack from the core's sdkconfig (5120 on 3.3.x, only 4096 on 4.x), and the
// certificate handshake runs in this task.
#define PGP_HOST_STACK 6144
static TaskHandle_t gHostTask = nullptr;

static void hostTask(void *) {
  nimble_port_run();  // returns after nimble_port_stop()
  gHostTask = nullptr;
  vTaskDelete(nullptr);
}

bool pgpBleStart(const PgpSecrets &s, uint8_t targetConns, bool autocatch, bool autospin) {
  if (gRunning) return true;
  memcpy(&gSec, &s, sizeof(gSec));
  buildAdv(gSec.icon);
  gClients.clear();
  gTarget = targetConns ? targetConns : 1;
  gCatch = autocatch;
  gSpin = autospin;
  memset(gAddr, 0, sizeof(gAddr));
  if (!gQueue) gQueue = xQueueCreate(16, sizeof(PgpBleEvent));
  for (int i = 0; i < PGP_MAX_CONN; i++) {
    if (gPressTimer[i]) continue;
    esp_timer_create_args_t a;
    memset(&a, 0, sizeof(a));
    a.callback = pressTimer;
    a.arg = (void *)(intptr_t)i;
    a.name = "pgp_press";
    esp_timer_create(&a, &gPressTimer[i]);
  }
  xQueueReset(gQueue);

  // only the BT interface takes the clone's MAC: Wi-Fi and ESP-NOW keep theirs
  esp_err_t err = esp_iface_mac_addr_set(gSec.mac, ESP_MAC_BT);
  if (err != ESP_OK) {
    log_e("pgp: set BT MAC failed: %d", err);
    return false;
  }
  err = nimble_port_init();
  if (err != ESP_OK) {
    log_e("pgp: nimble_port_init failed: %d", err);
    return false;
  }

  ble_hs_cfg.sync_cb = onSync;
  ble_hs_cfg.reset_cb = onReset;
  ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
  // as pgpemu: bonding, Just Works, legacy pairing
  ble_hs_cfg.sm_io_cap = BLE_HS_IO_NO_INPUT_OUTPUT;
  ble_hs_cfg.sm_bonding = 1;
  ble_hs_cfg.sm_mitm = 0;
  ble_hs_cfg.sm_sc = 0;
  ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
  ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;

  ble_svc_gap_init();
  ble_svc_gatt_init();
  buildServices();
  int rc = ble_gatts_count_cfg(svcs);
  if (rc == 0) rc = ble_gatts_add_svcs(svcs);
  if (rc != 0) {
    log_e("pgp: GATT table failed rc=%d", rc);
    nimble_port_deinit();
    return false;
  }
  ble_svc_gap_device_name_set(pgpIconName(gSec.icon));
  ble_att_set_preferred_mtu(500);
  ble_store_config_init();

  gRunning = true;
  gAdvErr = 0;
  if (xTaskCreatePinnedToCore(hostTask, "pgp_host", PGP_HOST_STACK, nullptr, configMAX_PRIORITIES - 4,
                              &gHostTask, tskNO_AFFINITY) != pdPASS) {
    log_e("pgp: host task failed");
    gRunning = false;
    nimble_port_deinit();
    return false;
  }
  return true;
}

void pgpBleStop() {
  if (!gRunning) return;
  gRunning = false;  // stops advertising restarts and pending presses
  for (int i = 0; i < PGP_MAX_CONN; i++)
    if (gPressTimer[i]) esp_timer_stop(gPressTimer[i]);
  if (gSynced) {
    advStop();
    for (auto &c : gClients.c)
      if (c.used) ble_gap_terminate(c.conn, BLE_ERR_REM_USER_CONN_TERM);
  }
  if (nimble_port_stop() == 0) nimble_port_deinit();
  gSynced = false;
  gClients.clear();
  memset(&gSec, 0, sizeof(gSec));  // secrets only live while running
}

bool pgpBleRunning() { return gRunning; }

void pgpBleSetAuto(bool autocatch, bool autospin) {
  gCatch = autocatch;
  gSpin = autospin;
}

int pgpBleLinks() { return gClients.used(); }
int pgpBleConnected() { return gClients.done(); }
bool pgpBleAdvertising() { return gRunning && gSynced && advActive(); }
int pgpBleAdvError() { return gAdvErr; }

bool pgpBleTake(PgpBleEvent &e) { return gQueue && xQueueReceive(gQueue, &e, 0) == pdTRUE; }

void pgpBleAddr(uint8_t out[6]) { memcpy(out, gAddr, 6); }
