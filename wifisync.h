#pragma once
#include <Arduino.h>
#include "pet.h"
#include "chess.h"
#include "weather.h"
#include "stackchan.h"

// Wi-Fi: the daily chess sync (and the time over NTP), the real weather
// for the background and, with USB, voice control from Stack-chan.
//
// Setup: the board opens a "TamaPoke" access point with a page
// (192.168.4.1) where the network, the password and (optionally) the city,
// the chess.com account and the xiaozhi.me MCP endpoint are entered from the phone.
// They're saved in NVS and the board never shows the networks or the passwords.
//
// Sync: connects, sets the clock (the city's zone or config.h's,
// with daylight saving), downloads /stats and the needed monthly archives from
// chess.com, adds the points and disconnects.
//
// Network task (core 0, doesn't freeze the screen): the weather every hour; with
// USB and an MCP endpoint configured it stays connected and serves xiaozhi (MCP over
// WebSocket): Stack-chan sees a few tools (status, eat, play...) and the
// commands run in the main loop (netTakeCommand/netGiveResult).

#define WIFI_AP_NAME "TamaPoke"

bool wifiHasCreds();
// the easy-regions checkbox shows as it is now; onReset erases the game when the page confirms it (true = done)
void wifiPortalStart(bool easyRegions, bool (*onReset)());
bool wifiPortalActive();
bool wifiPortalLoop();  // serves the page; true right when a network was saved
bool wifiPortalEasy();  // after saving: how they left the easy-regions checkbox (issue #13)
bool wifiPortalReset();  // wifiPortalLoop was true because of a reset: restart now, without saving
void wifiPortalStop();

// sync now: true if it went well (rep = what was earned, already added to p.points)
bool chessSync(Pet &p, ChessReport &rep);
// local day (rtcEpoch/86400) of the last good sync
uint32_t chessSyncDay();

void netBegin();            // starts the network task (at the end of setup)
void netRadioTake();        // the Meet page keeps the radio (from Stack-chan and the phone)
void netRadioGive();        // and gives it back: the network task reconnects
void netSetUsb(bool usb);   // with USB it stays connected for Stack-chan
void netSetAwake(bool awake);  // on battery, also while the board is awake (power.h netStayOnline)
bool netRadioOn();         // the Wi-Fi radio is on: the CPU must not light sleep
bool netSleepTake();        // before sleeping the CPU: true only with the radio off (and it won't turn on until netSleepGive)
void netSleepGive();
Weather weatherNow();       // the latest weather (valid = false if there's none or it's old)
void weatherRefresh();      // ask for the weather now (WX console)
// UTC time received from NTP since the last call (at boot and every hour,
// with the weather): the main loop corrects the clock with it
bool netTimeTake(uint32_t &utc);
// the portal's city, when the network task looks it up: 1 = set (time and weather already go
// by it), 2 = not found; 0 = nothing new since the last call
uint8_t netPlaceNews();
bool mcpConfigured();
bool mcpOnline();           // xiaozhi connected right now
uint32_t netStackFree();    // the least the network task's stack has had free (bytes; HEALTH)

// a Stack-chan command for the main loop: tool = MCP_* (stackchan.h)
struct NetCmd {
  uint32_t seq;
  uint8_t tool, a, b;  // a, b: arguments (stackchanArgs)
};
bool netTakeCommand(NetCmd &c);                      // doesn't block
void netGiveResult(uint32_t seq, const char *text);  // answer for Stack-chan
