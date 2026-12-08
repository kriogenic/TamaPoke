#pragma once
#include <stdint.h>
#include <stddef.h>
#include <ArduinoJson.h>
#include "pet.h"

// Tools that Stack-chan sees (xiaozhi, over MCP; the connection is in
// wifisync.cpp). Each MCP_* action does something to the pet and returns a
// sentence in Chinese for the assistant to relay. Only 4 tools are exposed
// (status, care, info, buy): xiaozhi trims the list if the agent
// has too many and the last to arrive disappear.
enum : uint8_t {
  MCP_STATUS = 0, MCP_FEED, MCP_PLAY, MCP_BATH, MCP_PET, MCP_SLEEP, MCP_WAKE,
  MCP_CANDY, MCP_MEDICINE, MCP_CHESS, MCP_POKEDEX, MCP_BUY, MCP_FARM, MCP_TOOL_COUNT
};
// by voice only cheap things are bought (a recognition mistake doesn't cost much)
#define MCP_BUY_MAX 5  // units per order

// what the sketch provides (what pet doesn't know)
struct StackchanCtx {
  const char *name = "";          // the companion's name (nickname or species; "" if none)
  void (*bath)() = nullptr;       // starts the bath animation
  const char *farmList = nullptr; // MCP_FARM: the list already written; nullptr = no SD card
};

void stackchanToolList(JsonArray tools);  // for tools/list
// name + tools/call arguments -> MCP_* action, -1 if it doesn't exist
// (also accepts the old names, one tool per action)
int stackchanFind(const char *name, JsonVariantConst args);
// tools/call arguments -> a, b (MCP_BUY: ITEM_* item and quantity)
void stackchanArgs(uint8_t tool, JsonVariantConst args, uint8_t &a, uint8_t &b);
void stackchanTool(Pet &pet, uint8_t tool, uint8_t a, uint8_t b, const StackchanCtx &ctx, char *out,
                   size_t cap);
