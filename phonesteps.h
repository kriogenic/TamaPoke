#pragma once
#include <stdint.h>

// Phone steps: an iPhone Shortcut (Shortcuts app) reads today's steps from the Health
// app and calls http://tamapoke.local/steps?n=STEPS&k=CODE. Only on the home network
// and with the board online (USB plugged in). CODE: 4 digits shown on the statistics
// page, so another device on the network can't touch the steps.
// The server lives in the network task (the other core); the steps reach the main
// loop through phoneStepsTake(), which is what touches the pet.
void phoneStepsLoop();     // network task, connected: starts the server if needed and serves
void phoneStepsStop();     // network task: on disconnect or when opening the portal
bool phoneStepsOn();
bool phoneStepsTake(uint32_t &n);  // main loop: the steps that arrived (once)
// Hockey practice (SuperDeker): another Shortcut asks for the minutes and calls
// http://tamapoke.local/hockey?min=MINUTES&k=CODE (the same code). They add up
bool phoneHockeyTake(uint16_t &min);  // main loop: the minutes that arrived since last time
// Home reward: a parent's phone Shortcut asks how many points and calls
// http://tamapoke.local/reward?pts=POINTS&k=CODE (from 0 to REWARD_PTS_REQ, pet.h; the same code)
bool phoneRewardTake(uint8_t &pts);   // main loop: the points that arrived since last time
uint16_t phoneStepsCode();         // the code (created at random the first time, NVS "phone")
