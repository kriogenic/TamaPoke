#include "batcurve.h"
#include "rtcbat.h"
#include "power.h"
#include "pin_config.h"  // defines XPOWERS_CHIP_AXP2101
#include <Wire.h>
#include <time.h>
#include <SensorPCF85063.hpp>
#include <XPowersLib.h>
#include <Preferences.h>
#include <esp_system.h>

static SensorPCF85063 rtc;
static XPowersPMU pmu;
static bool rtcOk = false;
static bool pmuOk = false;

bool rtcBegin() {
  rtcOk = rtc.begin(Wire, IIC_SDA, IIC_SCL);
  if (!rtcOk) Serial.println("PCF85063 not detected");
  return rtcOk;
}

uint32_t rtcEpoch() {
  if (!rtcOk) return 0;
  RTC_DateTime t = rtc.getDateTime();
  if (t.getYear() < 2025 || t.getYear() > 2120) return 0;  // no valid time
  struct tm tmv = {};
  tmv.tm_year = t.getYear() - 1900;
  tmv.tm_mon = t.getMonth() - 1;
  tmv.tm_mday = t.getDay();
  tmv.tm_hour = t.getHour();
  tmv.tm_min = t.getMinute();
  tmv.tm_sec = t.getSecond();
  time_t e = mktime(&tmv);  // default TZ = UTC, consistent with gmtime_r
  return e > 0 ? (uint32_t)e : 0;
}

void rtcSetEpoch(uint32_t e) {
  if (!rtcOk) return;
  time_t tt = e;
  struct tm tmv;
  gmtime_r(&tt, &tmv);
  rtc.setDateTime(RTC_DateTime(tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                               tmv.tm_hour, tmv.tm_min, tmv.tm_sec));
}

bool batBegin() {
  pmuOk = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL);
  if (!pmuOk) { Serial.println("AXP2101 not detected"); return false; }
  pmu.enableBattVoltageMeasure();
  pmu.enableVbusVoltageMeasure();  // POWER: a weak charger shows up in the VBUS voltage
  pmu.setSysPowerDownVoltage(BAT_HW_CUTOFF_MV);  // backup: the PMU cuts power if the firmware doesn't get there in time
  return true;
}

// Turns on the AMOLED's power. On the Waveshare 1.75 the panel (OLED VDD)
// hangs off the AXP2101's 3.3V BLDO1 rail. The firmware assumed it was
// on; if the PMU resets (total drain), BLDO1 stays OFF and the screen
// looks black even though everything else works. Call it BEFORE gfx->begin().
void pmuEnablePanel() {
  if (!pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) {
    Serial.println("AXP2101 not detected (pmuEnablePanel)");
    return;
  }
  pmu.setBLDO1Voltage(3300);   // OLED VDD
  pmu.enableBLDO1();
}

// the power state (I2C) is cached ~2 s: reading it on every loop frame
// added useless I2C traffic and could oscillate (brightness flicker)
static uint32_t powerCacheT = 0;
static int cachedPct = -1;
static bool cachedCharging = false, cachedUsb = true;

static BatMonitor mon;
static bool monDischarging = false;
static uint32_t pollMs = 2000;
void batSetPollMs(uint32_t ms) { pollMs = ms; }

static void refreshPower() {
  uint32_t now = millis();
  if (powerCacheT && now - powerCacheT < pollMs) return;
  powerCacheT = now ? now : 1;
  if (!pmuOk) { cachedPct = -1; cachedCharging = false; cachedUsb = true; return; }
  bool conn = pmu.isBatteryConnect();
  cachedCharging = pmu.isCharging();
  cachedUsb = pmu.isVbusIn();
  // While discharging, the percentage comes from a LiPo cell curve (batcurve.h); with USB or charging
  // the voltage rises from the charge and is useless, so the PMU's is used.
  bool discharging = conn && !cachedUsb && !cachedCharging;
  if (discharging != monDischarging) {
    mon.reset();
    mon.seed(cachedPct);  // on unplugging the percentage doesn't go up (the voltage is still inflated by the charge)
    monDischarging = discharging;
  }
  if (discharging) cachedPct = mon.sample((int)pmu.getBattVoltage(), now);
  else cachedPct = conn ? pmu.getBatteryPercent() : -1;
  if (cachedPct < 0 && conn) cachedPct = pmu.getBatteryPercent();  // no voltage reading
}

int batPercent() { refreshPower(); return cachedPct; }
bool batCharging() { refreshPower(); return cachedCharging; }
bool batShouldShutdown() { refreshPower(); return monDischarging && mon.shutdownNeeded(millis()); }
void batPowerOff() {
  if (pmuOk) pmu.shutdown();
  mon.reset();  // if it's still alive (e.g. USB was just plugged in) the whole time has to be met again
}
int batMillivolts() { return pmuOk ? (int)pmu.getBattVoltage() : 0; }
bool usbPresent() { refreshPower(); return cachedUsb; }
bool usbPresentNow() { return pmuOk ? pmu.isVbusIn() : true; }

void pwrSetup() {
  if (!pmuOk) return;
  pmu.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);
  pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
  pmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ);
  pmu.clearIrqStatus();
}

bool pwrShortPressed() {
  if (!pmuOk) return false;
  // the register is read by hand, not with getIrqStatus(): see pwrShortFromIrq (power.h)
  bool hit = pwrShortFromIrq(pmu.readRegister(XPOWERS_AXP2101_INTSTS2), XPOWERS_AXP2101_PKEY_SHORT_IRQ >> 8);
  if (hit) pmu.clearIrqStatus();
  return hit;
}

// ---------- diagnostics: shutdowns and charging ----------
// Why the ESP32 booted (esp_reset_reason) and why the PMU powered on and off last time
// (AXP2101 registers 20h and 21h: they keep the cause until the next power-on/off). The
// last boots are recorded in NVS ("diag"/"boots") to view them with POWER when the board
// gets back home; they don't change anything in the game.
struct BootRec {
  uint32_t epoch;
  uint16_t mv;
  uint8_t rst, pwrOn, pwrOff, usb;
};
#define BOOT_RECS 8

void powerBootLog(uint32_t epoch) {
  BootRec r = { epoch, (uint16_t)batMillivolts(), (uint8_t)esp_reset_reason(), 0, 0, 0 };
  if (pmuOk) {
    r.pwrOn = (uint8_t)pmu.getPowerOnSource();
    r.pwrOff = (uint8_t)pmu.getPowerOffSource();
    r.usb = pmu.isVbusIn();
  }
  BootRec v[BOOT_RECS] = {};
  Preferences p;
  p.begin("diag", false);
  p.getBytes("boots", v, sizeof(v));
  memmove(&v[1], &v[0], sizeof(BootRec) * (BOOT_RECS - 1));  // the most recent first
  v[0] = r;
  p.putBytes("boots", v, sizeof(v));
  p.end();
  Serial.printf("boot: reset %u, PMU on 0x%02x off 0x%02x, battery %u mV, usb %u\n", r.rst,
                r.pwrOn, r.pwrOff, r.mv, r.usb);
}

// register bits, by name
static void bits(uint8_t v, const char *const *nom, int n) {
  bool alguno = false;
  for (int i = 0; i < n; i++)
    if (v & (1 << i)) {
      Serial.printf("%s%s", alguno ? "+" : "", nom[i]);
      alguno = true;
    }
  if (!alguno) Serial.print("-");
}

void powerReport() {
  static const char *const RST[] = { "?",       "power-on", "external", "software", "panic",
                                     "int wdt", "task wdt", "wdt",     "sleep",    "brownout",
                                     "sdio",    "usb",       "jtag",    "efuse",    "glitch",
                                     "cpu" };
  static const char *const ON[] = { "PWR", "IRQ", "USB", "bat>3.3V", "battery" };
  static const char *const OFF[] = { "PWR long", "software", "PWR held", "Vsys low",
                                     "VBUS high", "DCDC low", "DCDC high", "temperature" };
  static const char *const CHG[] = { "trickle", "precharge", "constant current", "constant voltage", "charged", "stopped" };
  static const uint16_t LIM[] = { 100, 500, 900, 1000, 1500, 2000 };
  if (!pmuOk) Serial.println("now: no PMU");  // the recorded boots are shown anyway
  uint8_t st = pmuOk ? (uint8_t)pmu.getChargerStatus() : 0, icc = pmuOk ? pmu.getChargerConstantCurr() : 0,
          lim = pmuOk ? pmu.getVbusCurrentLimit() : 0;
  if (pmuOk)
    Serial.printf("now: usb %d (%u mV), battery %u mV %d%%, charging %d (%s), charge current %u mA, "
                "USB limit %u mA\n",
                pmu.isVbusIn(), pmu.getVbusVoltage(), pmu.getBattVoltage(), pmu.getBatteryPercent(),
                pmu.isCharging(), st < 6 ? CHG[st] : "?", icc <= 8 ? icc * 25 : 200 + (icc - 8) * 100,
                lim < 6 ? LIM[lim] : 0);
  BootRec v[BOOT_RECS] = {};
  Preferences p;
  p.begin("diag", true);
  p.getBytes("boots", v, sizeof(v));
  p.end();
  Serial.println("boots (latest first):");
  // an empty slot is all 0; a boot without an RTC (epoch 0) does count: it has a reset reason
  for (int i = 0; i < BOOT_RECS && (v[i].epoch || v[i].rst); i++) {
    time_t t = v[i].epoch;
    struct tm tm;
    gmtime_r(&t, &tm);  // wall time (like the RTC)
    if (v[i].epoch)
      Serial.printf("  %02d-%02d %02d:%02d", tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min);
    else
      Serial.print("  no time    ");
    Serial.printf(" reset %s | PMU on ", v[i].rst < 16 ? RST[v[i].rst] : "?");
    bits(v[i].pwrOn, ON, 5);
    Serial.print(", off before ");
    bits(v[i].pwrOff, OFF, 8);
    Serial.printf(" | battery %u mV, usb %u\n", v[i].mv, v[i].usb);
  }
}
