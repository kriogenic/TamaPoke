// Pokemon GO Plus emulator logic (pgp_cert / pgp_proto): crypto, handshake,
// LED patterns, button presses, secrets.csv and the idle switch-off.
#include "framework.h"
#include "../pgp_cert.h"
#include "../pgp_proto.h"

#include <string>
#include <vector>

// ---- crypto -----------------------------------------------------------------

TEST(pgp, reconnect_response_matches_pgpemu_vector) {
  // pgpemu main/pc/cert-test.c
  const uint8_t expected[16] = {0x1b, 0x77, 0xbc, 0x98, 0xad, 0x03, 0x54, 0x7e,
                                0x00, 0x49, 0xfa, 0x67, 0x5a, 0x10, 0x47, 0xd0};
  uint8_t key[16], chal[32], out[16];
  memset(key, 0x43, 16);
  memset(chal, 0x46, 32);
  pgpReconnectResponse(key, chal, out);
  CHECK(memcmp(out, expected, 16) == 0);
}

static void fillSecrets(PgpSecrets &s) {
  memset(&s, 0, sizeof(s));
  strcpy(s.name, "test");
  const uint8_t mac[6] = {0x98, 0xb6, 0xe9, 0x11, 0xe1, 0x46};
  memcpy(s.mac, mac, 6);
  for (int i = 0; i < 16; i++) s.key[i] = (uint8_t)(0x10 + i);
  for (int i = 0; i < 256; i++) s.blob[i] = (uint8_t)i;
}

TEST(pgp, challenge0_decrypts_with_the_device_key) {
  PgpSecrets s;
  fillSecrets(s);
  uint8_t chal[16], mainNonce[16], mainKey[16], outer[16];
  memset(chal, 0x41, 16);
  memset(mainNonce, 0x42, 16);
  memset(mainKey, 0x43, 16);
  memset(outer, 0x44, 16);
  PgpChallengeData out;
  pgpGenChal0(s.mac, s.key, s.blob, chal, mainNonce, mainKey, outer, &out);

  // what the app does (cert-test.c test_decrypt_chal_0)
  PgpAes a;
  pgpAesSetKey(&a, s.key);
  PgpMainChallenge main;
  pgpAesCtr(&a, out.nonce, out.encrypted_main_challenge, 80, (uint8_t *)&main);
  uint8_t encNonce[16], hash[16];
  pgpEncryptBlock(&a, out.encrypted_hash, out.nonce, encNonce);
  pgpAesHash(&a, out.nonce, (const uint8_t *)&main, 80, hash);
  CHECK(memcmp(hash, encNonce, 16) == 0);

  const uint8_t rev[6] = {0x46, 0xe1, 0x11, 0xe9, 0xb6, 0x98};
  CHECK(memcmp(main.bt_addr, rev, 6) == 0);
  CHECK(memcmp(out.bt_addr, rev, 6) == 0);
  CHECK(memcmp(main.key, mainKey, 16) == 0);
  CHECK(memcmp(out.blob, s.blob, 256) == 0);

  uint8_t got[16];
  pgpAesSetKey(&a, main.key);
  pgpAesCtr(&a, main.nonce, main.encrypted_challenge, 16, got);
  CHECK(memcmp(got, chal, 16) == 0);
}

TEST(pgp, next_challenge_round_trip) {
  uint8_t key[16], nonce[16], data[16], got[16];
  memset(key, 0x43, 16);
  memset(nonce, 0x42, 16);
  for (int i = 0; i < 16; i++) data[i] = (uint8_t)(i * 7);
  PgpNextChallenge c;
  memset(&c, 0, sizeof(c));
  pgpGenNextChal(data, key, nonce, &c);
  CHECK(pgpDecryptNext((const uint8_t *)&c, key, got));
  CHECK(memcmp(got, data, 16) == 0);

  c.encrypted_hash[0] ^= 1;  // tampered
  CHECK(!pgpDecryptNext((const uint8_t *)&c, key, got));
}

TEST(pgp, next_challenge_default_block_is_aa) {
  uint8_t key[16], nonce[16], got[16];
  memset(key, 1, 16);
  memset(nonce, 2, 16);
  PgpNextChallenge c;
  pgpGenNextChal(nullptr, key, nonce, &c);
  CHECK(pgpDecryptNext((const uint8_t *)&c, key, got));
  CHECK_EQ((int)got[0], 0xaa);
  for (int i = 1; i < 16; i++) CHECK_EQ((int)got[i], 0);
}

// ---- handshake ----------------------------------------------------------------

TEST(pgp, full_handshake_walk) {
  PgpSecrets s;
  fillSecrets(s);
  PgpClients cl;
  cl.clear();
  PgpClient *c = cl.findOrAdd(7);
  CHECK(c != nullptr);

  PgpHsOut o = pgpHsSubscribe(*c, true, s);
  CHECK(o.notify);
  CHECK_EQ((int)o.notifyData[0], 0);
  CHECK_EQ((int)c->certLen, PGP_CHAL0_LEN);
  CHECK_EQ((int)c->state, (int)PGP_HS_START);

  uint8_t twenty[20] = {0};
  o = pgpHsWrite(*c, twenty, 20);
  CHECK(o.notify);
  CHECK_EQ((int)o.notifyData[0], 1);
  CHECK_EQ((int)c->certLen, PGP_NEXT_LEN);
  CHECK_EQ((int)c->cert[0], 1);
  // the app can decrypt our next challenge with the session key
  uint8_t got[16];
  CHECK(pgpDecryptNext(c->cert, c->sessionKey, got));

  // the app answers with its own challenge; we decrypt it and send it back
  uint8_t appData[16];
  for (int i = 0; i < 16; i++) appData[i] = (uint8_t)(0xa0 + i);
  uint8_t nonce[16];
  memset(nonce, 9, 16);
  PgpNextChallenge appChal;
  memset(&appChal, 0, sizeof(appChal));
  pgpGenNextChal(appData, c->sessionKey, nonce, &appChal);
  o = pgpHsWrite(*c, (const uint8_t *)&appChal, sizeof(appChal));
  CHECK(o.notify);
  CHECK_EQ((int)o.notifyData[0], 2);
  CHECK_EQ((int)c->certLen, 20);
  CHECK_EQ((int)c->cert[0], 2);
  CHECK(memcmp(c->cert + 4, appData, 16) == 0);
  CHECK(!o.done);

  o = pgpHsWrite(*c, (const uint8_t *)&appChal, sizeof(appChal));
  CHECK(o.done);
  const uint8_t fin[4] = {0x04, 0x00, 0x23, 0x00};
  CHECK(memcmp(o.notifyData, fin, 4) == 0);
  CHECK_EQ((int)c->state, (int)PGP_HS_DONE);
  CHECK_EQ(cl.done(), 1);
}

TEST(pgp, wrong_first_length_waits) {
  PgpSecrets s;
  fillSecrets(s);
  PgpClient c;
  memset(&c, 0, sizeof(c));
  pgpHsSubscribe(c, true, s);
  uint8_t bad[5] = {0};
  PgpHsOut o = pgpHsWrite(c, bad, 5);
  CHECK(!o.notify);
  CHECK_EQ((int)c.state, (int)PGP_HS_START);
}

TEST(pgp, short_write_in_later_state_does_not_overrun) {
  PgpSecrets s;
  fillSecrets(s);
  PgpClient c;
  memset(&c, 0, sizeof(c));
  pgpHsSubscribe(c, true, s);
  uint8_t twenty[20] = {0};
  pgpHsWrite(c, twenty, 20);
  uint8_t tiny[3] = {1, 2, 3};
  PgpHsOut o = pgpHsWrite(c, tiny, 3);  // padded like pgpemu, no read past 3 bytes
  CHECK(o.notify);
  CHECK_EQ((int)c.state, (int)PGP_HS_FINAL);
}

TEST(pgp, reconnect_path) {
  PgpSecrets s;
  fillSecrets(s);
  PgpClient c;
  memset(&c, 0, sizeof(c));
  c.hasReconnectKey = true;
  memset(c.reconnectChallenge, 0x46, 32);
  memset(c.sessionKey, 0x43, 16);
  PgpHsOut o = pgpHsSubscribe(c, true, s);
  CHECK_EQ((int)o.notifyData[0], 3);
  CHECK_EQ((int)c.certLen, 36);
  CHECK_EQ((int)c.state, (int)PGP_HS_RECON1);

  uint8_t twenty[20] = {0};
  o = pgpHsWrite(c, twenty, 20);
  CHECK_EQ((int)o.notifyData[2], 1);

  uint8_t req[36];
  memset(req, 0, 4);
  memset(req + 4, 0x46, 32);
  o = pgpHsWrite(c, req, 36);
  CHECK_EQ((int)o.notifyData[0], 5);
  const uint8_t expected[16] = {0x1b, 0x77, 0xbc, 0x98, 0xad, 0x03, 0x54, 0x7e,
                                0x00, 0x49, 0xfa, 0x67, 0x5a, 0x10, 0x47, 0xd0};
  CHECK(memcmp(c.cert + 4, expected, 16) == 0);

  uint8_t five[5] = {0};
  o = pgpHsWrite(c, five, 5);
  CHECK(o.done);
  CHECK_EQ((int)o.notifyData[2], 2);
}

TEST(pgp, client_table_limits_and_drop) {
  PgpClients cl;
  cl.clear();
  CHECK(cl.findOrAdd(1) != nullptr);
  CHECK(cl.findOrAdd(2) != nullptr);
  CHECK(cl.findOrAdd(3) == nullptr);  // PGP_MAX_CONN = 2
  CHECK(cl.findOrAdd(1) == cl.find(1));
  CHECK_EQ(cl.used(), 2);
  cl.drop(1);
  CHECK(cl.find(1) == nullptr);
  CHECK_EQ(cl.used(), 1);
  CHECK(cl.findOrAdd(3) != nullptr);
}

TEST(pgp, unsubscribe_stops_notify_only) {
  PgpSecrets s;
  fillSecrets(s);
  PgpClient c;
  memset(&c, 0, sizeof(c));
  pgpHsSubscribe(c, true, s);
  PgpHsOut o = pgpHsSubscribe(c, false, s);
  CHECK(!o.notify);
  CHECK(!c.notify);
}

// ---- LED patterns -------------------------------------------------------------

struct Led {
  uint8_t dur, r, g, b;
};

static std::vector<uint8_t> pattern(std::initializer_list<Led> leds) {
  std::vector<uint8_t> v = {0, 0, 0, (uint8_t)leds.size()};
  for (const Led &l : leds) {
    v.push_back(l.dur);
    v.push_back((uint8_t)((l.g << 4) | l.r));
    v.push_back(l.b);
  }
  return v;
}

static PgpDecision decode(const std::vector<uint8_t> &v, bool ac = true, bool as = true) {
  return pgpDecodeLed(v.data(), v.size(), ac, as);
}

static const Led OFF = {10, 0, 0, 0};
static const Led R = {10, 0xf, 0, 0};
static const Led G = {10, 0, 0xf, 0};
static const Led B = {10, 0, 0, 0xf};
static const Led Y = {10, 0xf, 0xf, 0};
static const Led W = {3, 8, 8, 8};
static const Led PINK = {10, 0xf, 0, 0xf};

TEST(pgp, led_off) { CHECK_EQ((int)decode(pattern({OFF, OFF})).ev, (int)PGP_EV_LEDS_OFF); }

TEST(pgp, led_pokemon_near_presses_only_with_autocatch) {
  auto p = pattern({G, OFF, G, OFF, G, OFF});
  PgpDecision d = decode(p, true, false);
  CHECK_EQ((int)d.ev, (int)PGP_EV_MON_NEAR);
  CHECK(d.press);
  CHECK_EQ(d.patternMs, 6u * 10 * 50);
  CHECK(!decode(p, false, true).press);
}

TEST(pgp, led_new_pokemon_always_presses) {
  PgpDecision d = decode(pattern({Y, OFF, Y, OFF}), false, false);
  CHECK_EQ((int)d.ev, (int)PGP_EV_NEW_MON_NEAR);
  CHECK(d.press);
}

TEST(pgp, led_stop_presses_only_with_autospin) {
  auto p = pattern({B, OFF, B, OFF});
  CHECK_EQ((int)decode(p).ev, (int)PGP_EV_STOP_NEAR);
  CHECK(decode(p, false, true).press);
  CHECK(!decode(p, true, false).press);
}

TEST(pgp, led_bag_full_and_box_full_and_no_balls) {
  CHECK_EQ((int)decode(pattern({W, W, W})).ev, (int)PGP_EV_BAG_FULL);
  CHECK_EQ((int)decode(pattern({W, W, W})).shakes, 0);  // white, but no ball thrown
  CHECK_EQ((int)decode(pattern({R, R})).ev, (int)PGP_EV_BOX_FULL);
  CHECK_EQ((int)decode(pattern({R, OFF, R, OFF})).ev, (int)PGP_EV_BALLS_EMPTY);
  CHECK(!decode(pattern({R, R})).press);
}

TEST(pgp, led_caught_after_three_shakes) {
  PgpDecision d = decode(pattern({W, OFF, OFF, W, OFF, OFF, W, OFF, OFF, G, B, G, B}));
  CHECK_EQ((int)d.ev, (int)PGP_EV_CAUGHT);
  CHECK_EQ((int)d.shakes, 3);
  CHECK(!d.press);
}

TEST(pgp, led_fled_after_one_shake) {
  PgpDecision d = decode(pattern({W, OFF, OFF, R, OFF, R}));
  CHECK_EQ((int)d.ev, (int)PGP_EV_FLED);
  CHECK_EQ((int)d.shakes, 1);
}

TEST(pgp, led_spun) {
  PgpDecision d = decode(pattern({R, G, B, R, G, B}));
  CHECK_EQ((int)d.ev, (int)PGP_EV_SPUN);
  CHECK(!d.press);
}

TEST(pgp, led_unknown_presses_if_any_auto) {
  auto p = pattern({PINK, OFF});
  CHECK_EQ((int)decode(p).ev, (int)PGP_EV_UNKNOWN);
  CHECK(decode(p, false, true).press);
  CHECK(!decode(p, false, false).press);
}

TEST(pgp, led_count_beyond_buffer_is_clamped) {
  std::vector<uint8_t> v = {0, 0, 0, 31, 10, 0xf0, 0};  // claims 31, holds 1 (green)
  PgpDecision d = pgpDecodeLed(v.data(), v.size(), true, true);
  CHECK_EQ((int)d.ev, (int)PGP_EV_MON_NEAR);
  CHECK_EQ((int)pgpDecodeLed(v.data(), 3, true, true).ev, (int)PGP_EV_NONE);
}

TEST(pgp, event_names_cover_all) {
  for (int e = 0; e < PGP_EV_COUNT; e++) CHECK(pgpEventName((PgpEvent)e)[0] != '?');
}

// ---- button presses ---------------------------------------------------------

TEST(pgp, press_delay_window) {
  CHECK_EQ(pgpPressDelay(0, 5000), 1000);
  CHECK_EQ(pgpPressDelay(1500, 5000), 2500);
  CHECK_EQ(pgpPressDelay(1501, 5000), 1000);
  CHECK_EQ(pgpPressDelay(0, 1000), -1);  // pattern over before the press
  CHECK_EQ(pgpPressDelay(0, 1001), 1000);
}

TEST(pgp, button_pattern_shape) {
  for (uint32_t r1 = 0; r1 < 12; r1++) {
    for (uint32_t r2 = 0; r2 < 12; r2++) {
      uint8_t out[2];
      pgpButtonPattern(r1, r2, out);
      CHECK(out[0] <= 3);
      uint16_t pat = (uint16_t)((out[0] << 8) | out[1]);
      int bits = 0, runs = 0;
      bool prev = false;
      for (int i = 9; i >= 0; i--) {
        bool on = (pat >> i) & 1;
        bits += on;
        if (on && !prev) runs++;
        prev = on;
      }
      CHECK_RANGE(bits, 5, 10);  // at least 250 ms held
      CHECK_EQ(runs, 1);         // one press, no gaps
    }
  }
}

// ---- secrets.csv ---------------------------------------------------------------

static std::string hex(int n, int start) {
  std::string s;
  char b[4];
  for (int i = 0; i < n; i++) {
    snprintf(b, sizeof(b), "%02x", (start + i) & 0xff);
    s += b;
  }
  return s;
}

static std::string row(const char *name) {
  return std::string(name) + ",98:b6:e9:11:e1:46," + hex(16, 0x10) + "," + hex(256, 0);
}

TEST(pgp, csv_good_row) {
  std::string line = row("\"My PGP\"");
  PgpSecrets s;
  CHECK_EQ((int)pgpCsvLine(&line[0], true, true, &s), (int)PGP_CSV_ROW);
  CHECK_STREQ(s.name, "My PGP");
  CHECK_EQ((int)s.mac[0], 0x98);
  CHECK_EQ((int)s.mac[5], 0x46);
  CHECK_EQ((int)s.key[15], 0x1f);
  CHECK_EQ((int)s.blob[255], 0xff);
}

static std::string row5(const char *name, const char *icon) {
  return std::string(name) + "," + icon + ",98:b6:e9:11:e1:46," + hex(16, 0x10) + "," + hex(256, 0);
}

TEST(pgp, csv_icon_column) {
  for (int i = 0; i < PGP_ICON_COUNT; i++) {
    char ic[2] = {(char)('0' + i), 0};
    std::string line = row5("Mine", ic);
    PgpSecrets s;
    CHECK_EQ((int)pgpCsvLine(&line[0], false, true, &s), (int)PGP_CSV_ROW);
    CHECK_STREQ(s.name, "Mine");
    CHECK_EQ((int)s.icon, i);
    CHECK_EQ((int)s.mac[0], 0x98);
    CHECK_EQ((int)s.key[15], 0x1f);
    CHECK_EQ((int)s.blob[255], 0xff);
  }
  std::string spaced = row5("Mine", " 2 ");
  PgpSecrets s;
  CHECK_EQ((int)pgpCsvLine(&spaced[0], false, true, &s), (int)PGP_CSV_ROW);
  CHECK_EQ((int)s.icon, 2);
  // the old four columns (pgpemu's secrets_to_csv.py) still read, as icon 0
  std::string old = row("Old");
  CHECK_EQ((int)pgpCsvLine(&old[0], false, true, &s), (int)PGP_CSV_ROW);
  CHECK_EQ((int)s.icon, 0);
  std::string header = "name,icon,mac,key,blob";
  CHECK_EQ((int)pgpCsvLine(&header[0], true, true, nullptr), (int)PGP_CSV_SKIP);
}

TEST(pgp, csv_bad_icon) {
  const char *bad[] = {"3", "9", "-1", "", "x", "01", "1.0"};
  for (const char *b : bad) {
    std::string line = row5("Mine", b);
    CHECK_EQ((int)pgpCsvLine(&line[0], false, true, nullptr), (int)PGP_CSV_BAD);
  }
  std::string six = row5("Mine", "0") + ",extra";
  CHECK_EQ((int)pgpCsvLine(&six[0], false, true, nullptr), (int)PGP_CSV_BAD);
}

TEST(pgp, icon_names) {
  CHECK_STREQ(pgpIconName(0), "Pokemon GO Plus");
  CHECK_STREQ(pgpIconName(1), "EbisuEbisu test");
  CHECK_STREQ(pgpIconName(2), "Pokemon PBP");
  CHECK_STREQ(pgpIconName(PGP_ICON_COUNT), "Pokemon GO Plus");  // out of range: the default
  // each fits the 31-byte advert with the flags (3) and service data (7)
  for (int i = 0; i < PGP_ICON_COUNT; i++) CHECK(strlen(pgpIconName(i)) + 2 <= 31 - 3 - 7);
}

TEST(pgp, csv_skips_bom_header_comments_blank) {
  std::string bomHeader = "\xEF\xBB\xBFname,mac,key,blob\r\n";
  CHECK_EQ((int)pgpCsvLine(&bomHeader[0], true, true, nullptr), (int)PGP_CSV_SKIP);
  std::string comment = "  # my devices";
  CHECK_EQ((int)pgpCsvLine(&comment[0], false, true, nullptr), (int)PGP_CSV_SKIP);
  std::string blank = "   \r\n";
  CHECK_EQ((int)pgpCsvLine(&blank[0], false, true, nullptr), (int)PGP_CSV_SKIP);
  // after a device row, a line called "name..." is data, not a header
  std::string late = "name," + row("x").substr(2);
  CHECK(pgpCsvLine(&late[0], false, false, nullptr) != PGP_CSV_SKIP);
}

TEST(pgp, csv_bad_rows) {
  std::string cols = "a,b,c";
  CHECK_EQ((int)pgpCsvLine(&cols[0], false, true, nullptr), (int)PGP_CSV_BAD);
  std::string longName = row("abcdefghijklmnop");  // 16 chars, max is 15
  CHECK_EQ((int)pgpCsvLine(&longName[0], false, true, nullptr), (int)PGP_CSV_BAD);
  std::string shortKey = std::string("x,98b6e911e146,") + hex(15, 0) + "," + hex(256, 0);
  CHECK_EQ((int)pgpCsvLine(&shortKey[0], false, true, nullptr), (int)PGP_CSV_BAD);
  std::string badHex = std::string("x,98b6e911e1zz,") + hex(16, 0) + "," + hex(256, 0);
  CHECK_EQ((int)pgpCsvLine(&badHex[0], false, true, nullptr), (int)PGP_CSV_BAD);
}

TEST(pgp, hex_accepts_0x_and_separators) {
  uint8_t out[3];
  CHECK(pgpParseHex("0x01 0x02 0xFF", out, 3));  // commas split CSV columns, so not here
  CHECK_EQ((int)out[2], 0xff);
  CHECK(pgpParseHex("01-02:03", out, 3));
  CHECK(!pgpParseHex("010", out, 3));     // odd digit count
  CHECK(!pgpParseHex("01020304", out, 3)); // too many
}

// ---- idle auto-off -------------------------------------------------------------

TEST(pgp, idle_expires_after_five_minutes_without_phone) {
  CHECK(!pgpIdleExpired(299999, 0, false, PGP_IDLE_OFF_MS));
  CHECK(pgpIdleExpired(300000, 0, false, PGP_IDLE_OFF_MS));
  CHECK(!pgpIdleExpired(10000000, 0, true, PGP_IDLE_OFF_MS));  // connected: never
  // countdown restarts from the last disconnect
  CHECK(!pgpIdleExpired(500000, 400000, false, PGP_IDLE_OFF_MS));
  // millis() wrap
  CHECK(pgpIdleExpired(100000, 0xFFFFFFFFu - 250000, false, PGP_IDLE_OFF_MS));
  // enabled from a tap later in the same loop pass: since is ahead of now
  CHECK(!pgpIdleExpired(1000, 1005, false, PGP_IDLE_OFF_MS));
}

TEST(pgp, led_brightness_and_slider) {
  CHECK(pgpLedDuty(100) == 4095);
  CHECK(pgpLedDuty(PGP_LED_MIN) > 0);
  CHECK(pgpLedDuty(0) == pgpLedDuty(PGP_LED_MIN));  // a bad saved value never goes out of range
  CHECK(pgpLedDuty(255) == 4095);
  for (int p = PGP_LED_MIN; p < 100; p++) CHECK(pgpLedDuty(p + 1) > pgpLedDuty(p));
  // the slider: its ends, past them, and every step reachable without going back
  CHECK(pgpLedAt(-50, 220) == PGP_LED_MIN);
  CHECK(pgpLedAt(0, 220) == PGP_LED_MIN);
  CHECK(pgpLedAt(220, 220) == 100);
  CHECK(pgpLedAt(400, 220) == 100);
  for (int x = 0; x < 220; x++) {
    int d = pgpLedAt(x + 1, 220) - pgpLedAt(x, 220);
    CHECK(d == 0 || d == 1);
  }
}
