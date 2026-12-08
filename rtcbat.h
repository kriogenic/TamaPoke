#pragma once
#include <Arduino.h>

// PCF85063 RTC: persistent time while the board has power
bool rtcBegin();
uint32_t rtcEpoch();             // unix seconds; 0 if the RTC isn't valid
void rtcSetEpoch(uint32_t e);

// AXP2101 PMU: battery state
bool batBegin();
void pmuEnablePanel();           // turns on BLDO1 (OLED VDD 3.3V); call before gfx->begin()
void batSetPollMs(uint32_t ms);   // how often the PMU is read over I2C (longer with the screen off)
int batPercent();                // 0-100, -1 if no battery is connected
bool batCharging();
int batMillivolts();               // battery voltage in mV, 0 if there's no reading
bool batShouldShutdown();          // discharged to the safe limit (batcurve.h): save and power off
void batPowerOff();                // physical power-off by the PMU
bool usbPresent();
bool usbPresentNow();             // uncached (one I2C read): to decide whether it can sleep

// AXP2101 PWR button: long press 4s = physical power-off (RTC stays alive);
// the short press is handled by the firmware (screen on/off)
void pwrSetup();
bool pwrShortPressed();  // poll in the loop

// diagnostics (POWER console): why the board booted and shut down, and how charging is going
void powerBootLog(uint32_t epoch);  // at boot: records this boot (the last 8, in NVS)
void powerReport();                 // charging state now and the last boots
