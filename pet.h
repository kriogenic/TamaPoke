#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <stddef.h>  // offsetof

// 1 tick = 1 minute of game time. Lower this value to test faster
// (e.g. 5000UL = stats drop 12x faster).
#define PET_TICK_MS 60000UL
// Level (issue #8): goes with evolution. In each stage it rises to the species' evolution level
// (the one from the games: Bulbasaur 16, Ivysaur 32) right at the age it's due to
// evolve; if it doesn't evolve then, and in final forms, +1 every LEVEL_SLOW_MIN.
// See levelOf.
#define LEVEL_SLOW_MIN 240
#define LEVEL_MAX 100
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
#define EVOLVE_ANIM_MS 5200UL              // evolution animation (longer = more epic)
#define CEREMONY_MS 10000UL                // length of the farewell on screen
#define FAREWELL_AGE_MIN (7UL * 24 * 60)   // says goodbye after 7 days of play (in final form)
// evolution by age, the same for everyone: the 1st at 3 days, the 2nd at 5 (a
// 3rd, which doesn't exist in any line, at 7). Each care mistake delays it
// EVO_MISTAKE_MIN. It also has to be well cared for (everything >= 40).
#define EVO1_AGE_MIN (3UL * 24 * 60)
#define EVO2_AGE_MIN (5UL * 24 * 60)
#define EVO3_AGE_MIN (7UL * 24 * 60)
#define EVO_MISTAKE_MIN 120
#define RUNAWAY_TICKS 60                   // runs away after 1 h with EVERYTHING at zero
#define SICK_MISTAKE_MIN 120               // sick without medicine: one care mistake every 2 h
#define SELF_MED_MIN 10                    // sick and awake for 10 min: takes one from the bag by itself
// on mains power and with nobody looking after it, it takes care of itself, but only up to
// half: when something drops below AUTO_CARE_FROM it raises it to AUTO_CARE_LEVEL. One thing
// per minute (eat, wash, rest, play)
#define AUTO_CARE_LEVEL 50
#define AUTO_CARE_FROM 40
// Pokedex size. pet.h doesn't include dex.h (they're big static tables
// and would be duplicated in every .cpp), so it goes here and pet.cpp checks that it
// matches DEX_COUNT.
#define PET_DEX_MAX 1025
#define PET_DEX_BYTES ((PET_DEX_MAX + 7) / 8)

// milliseconds left until `deadline` (0 if it already passed, or if deadline==0:
// "timer inactive"). All the game's timers (dialogs,
// animations) are stored as an absolute instant "deadline = millis() +
// duration" and used to be compared with millis() < deadline / millis() > deadline;
// that breaks when millis() wraps around after ~49.7 days of uptime. The
// unsigned subtraction, reinterpreted as signed, is safe across that
// wrap as long as the real interval is far below ~24.8 days (here the
// longest timer is ~12 s), without changing how the deadline is stored.
static inline uint32_t timeLeft(uint32_t deadline) {
  if (!deadline) return 0;
  int32_t left = (int32_t)(deadline - millis());
  return left > 0 ? (uint32_t)left : 0;
}

// end-of-cycle ceremonies (COLLECT: goes to the farm, neutral ending)
enum : uint8_t { CER_NONE = 0, CER_FAREWELL, CER_RUNAWAY, CER_RELEASE, CER_COLLECT };
// why it can't evolve now (Pet::evoBlock): egg or in a ceremony, final form,
// not old enough yet, some need below 40, its forms are on the farm, asleep
enum : uint8_t { EVO_OK = 0, EVO_BUSY, EVO_FINAL, EVO_WAIT, EVO_NEEDS, EVO_FARM, EVO_ASLEEP };

// Shop and bag (the player's: they last across companions). Points are earned
// playing chess (see chess.h); basic food, bathing and sleeping are free.
enum : uint8_t {
  ITEM_CANDY = 0, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_SHINY_CHARM,
  ITEM_EGG_COMMON, ITEM_EGG_RARE, ITEM_EGG_LEGEND,
  ITEM_POTION_EVO,  // at the end: a bag saved earlier still lines up
  ITEM_MEGA_STONE,  // mega evolution stone (a sports event won each day also gives one)
  // from leisure (fun.h): not sold. Fruits: +FRUIT_GAIN to one stat (the golden one, to all three)
  ITEM_FRUIT_STA, ITEM_FRUIT_RES, ITEM_FRUIT_VIT, ITEM_FRUIT_GOLD,
  ITEM_FISH,        // very filling food
  ITEM_PEARL,       // makes it completely happy
  ITEM_MEGA_SHARD,  // SHARDS_PER_STONE make a mega evolution stone (by themselves)
  ITEM_EGG_WATER, ITEM_EGG_FOSSIL,
  ITEM_POTION_END,  // stamina potion: not sold (leisure and grass); at the end because of the saved bag
  ITEM_MINT,        // mint (issue #19): another random nature. Sold; at the end because of the saved bag
  ITEM_SHINY_CANDY, // shiny candy: the companion turns shiny right away. Sold; at the end because of the saved bag
  ITEM_COUNT
};
// what's sold, in the order of the shop and the bag page (6 rows of 2)
static const uint8_t SHOP_LIST[] = { ITEM_CANDY, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_SHINY_CHARM,
                                     ITEM_EGG_COMMON, ITEM_EGG_RARE, ITEM_EGG_LEGEND, ITEM_POTION_EVO,
                                     ITEM_MEGA_STONE, ITEM_MINT, ITEM_SHINY_CANDY };
#define SHOP_COUNT ((int)(sizeof(SHOP_LIST) / sizeof(SHOP_LIST[0])))
#define FUN_ITEM0 ITEM_FRUIT_STA          // the leisure ones: the bag's "harvest" page
#define FUN_ITEMS (ITEM_POTION_END + 1 - FUN_ITEM0)  // not the mint or the shiny candy: they go with the shop stuff
// one price per item (0: not sold); the non-zero ones are SHOP_LIST's
static const uint16_t ITEM_PRICE[] = { 2, 3, 5, 5, 50, 10, 30, 100, 100, 150,  // the shop ones
                                       0, 0, 0, 0, 0, 0, 0, 0, 0, 0,            // from leisure and the grass
                                       50, 500 };                              // the mint and the shiny candy
static_assert(sizeof(ITEM_PRICE) / sizeof(ITEM_PRICE[0]) == ITEM_COUNT, "an item price is missing");
// rewards hidden in the main screen's grass: one a day (small), one a week (Monday
// to Sunday, somewhat better) and one a month (good). The most valuable one left comes out; they give no points
enum : uint8_t { GRASS_NONE = 0, GRASS_DAY, GRASS_WEEK, GRASS_MONTH };
struct GrassPrize {
  uint8_t item, qty;
  uint8_t item2;  // a second item (0xFF = none)
};
// mega evolution (mega.h): a stone grants it for a day and then it goes back to its form
#define MEGA_SECONDS (24UL * 3600)
enum : uint8_t { MEGA_OK = 0, MEGA_NO_FORM, MEGA_ALREADY, MEGA_NO_STONE, MEGA_BUSY };
// egg types (ITEM_EGG_COMMON + type) and their base chance (%) of a rare
// or legendary; the rest is common. Care and the farewell improve it.
// The leisure ones: water (fishing: a water type hatches) and fossil (mine: a fossil).
enum : uint8_t { EGG_COMMON = 0, EGG_RARE, EGG_LEGEND, EGG_WATER, EGG_FOSSIL, EGG_KINDS };
#define EGG_BASIC 3  // the shop ones (always shown on the choose-an-egg screen)
static const uint8_t EGG_RARE_PCT[EGG_KINDS] = { 10, 20, 30, 15, 0 };
static const uint8_t EGG_LEG_PCT[EGG_KINDS] = { 3, 6, 10, 2, 0 };
static inline uint8_t eggItem(uint8_t kind) {
  return kind == EGG_WATER ? ITEM_EGG_WATER : kind == EGG_FOSSIL ? ITEM_EGG_FOSSIL : ITEM_EGG_COMMON + kind;
}
// leisure (fun.h): the garden, the expedition, fruits per day and the chess luck
#define GARDEN_PLOTS 3
#define FRUITS_PER_DAY 3   // fruits that raise stats per day (per pokemon); the rest only fill it up
#define FRUIT_GAIN 3
#define SHARDS_PER_STONE 10
enum : uint8_t { LUCK_NONE = 0, LUCK_PLAYED, LUCK_WON };
enum : uint8_t { FRUIT_UP = 0, FRUIT_FULL, FRUIT_MAXED, FRUIT_NO };  // what eating a fruit did
// points book: where they come from (chess, steps, hockey, the rest: region, farm) and what
// they're spent on (shop and accessories, leisure), in weeks from Monday to Sunday
// (PT_PGO: Pokemon GO Plus, pgp.h. Earnings always go before PT_SHOP)
enum : uint8_t { PT_CHESS = 0, PT_STEPS, PT_HOCKEY, PT_REWARD, PT_PGO, PT_OTHER, PT_SHOP, PT_FUN, PT_KINDS };
// Pokemon GO Plus (pgp.h): every catch or stop counts; one point every PGO_ACT_PER_PT,
// at most PGO_PTS_MAX a day (chess is still what gives the most). Stops
// sometimes bring an item (1 in PGO_ITEM_ONE_IN), at most PGO_ITEMS_MAX a day
#define PGO_ACT_PER_PT 5
#define PGO_PTS_MAX 6
#define PGO_ITEM_ONE_IN 8
#define PGO_ITEMS_MAX 3
// hockey practice (SuperDeker): a phone Shortcut sends the minutes (phonesteps.h).
// One point every HOCKEY_MIN_PER_PT minutes of the day, at most HOCKEY_PTS_MAX a day
#define HOCKEY_MIN_PER_PT 5
#define HOCKEY_PTS_MAX 6
// home reward: a parent's phone Shortcut sends points (0 to REWARD_PTS_REQ each time, 0
// gives nothing; phonesteps.h); no daily cap and no small per-time cap (issue #13: the parent decides)
#define REWARD_PTS_REQ 100
struct PtsWeek {
  uint16_t week;                   // (day + 3) / 7: weeks starting on Monday
  uint16_t dayIn[7], dayOut[7];    // per day (0 = Monday): earned and spent
  uint16_t cat[PT_KINDS];          // by source / destination
  uint16_t wins;                   // chess games won
};
static inline uint16_t ptWeekOf(uint32_t day) { return (uint16_t)((day + 3) / 7); }
static inline uint8_t ptWeekday(uint32_t day) { return (uint8_t)((day + 3) % 7); }  // 0 = Monday
#define POTION_GAIN 5      // each strength/speed potion
// Stats (there's no fighting): each from 0 to 100, looks after something and in the events (sport.h)
// helps with the species stats it maps to.
//   strength (trAtk, strength potion): energy drops up to 50% more slowly; attack
//   speed (trSpe, speed potion): mood drops up to 50% more slowly; speed
//   stamina (trDef, from good care and its potion, which isn't sold): up to 60% less
//   chance of getting sick; HP and defence
// The reductions really are in minutes: at 50, one in four doesn't drop.
#define RES_GROW_MIN 180   // stamina: +1 for every 3 h in a row of good care (awake, or in the
                           // daytime with the screen off)
#define START_POINTS 10    // points at the start
// completing a region's pokedex (all its species raised at some point):
// points, a crown in the pokedex and a shiny legendary egg from that region
#define REGION_REWARD_PTS 200
#define EASY_REGION_REG 10  // easy regions: with 10 registered from one the next one opens
// steps (steps.h, with the accelerometer; also with the screen off, but not with
// the board fully powered off): one point for every
// STEP_PTS_EVERY, at most STEP_PTS_MAX a day; on reaching STEP_JOY_AT, the
// companion cheers up (a walk)
#define STEP_PTS_EVERY 1000
#define STEP_PTS_MAX 5
#define STEP_JOY_AT 3000
#define STEP_BONUS_AT 10000  // and on reaching 10000 in the day, STEP_BONUS_PTS more (once)
#define STEP_BONUS_PTS 10
// the outside weather the companion feels (the sketch sets it with the real one)
enum : uint8_t { PW_NONE = 0, PW_RAIN, PW_SNOW, PW_SUN };
// the individual's nature (drawn at birth; a mint changes it): one need drops a little
// faster and its favourite care pays off more. NAT_EASY has no quirks.
enum : uint8_t { NAT_EASY = 0, NAT_GLUTTON, NAT_PLAYFUL, NAT_TIDY, NAT_LAZY, NAT_COUNT };
// accessories (the player's: bought once and worn by whichever companion is there)
enum : uint8_t { ACC_BOW = 0, ACC_FLOWER, ACC_CAP, ACC_WITCH, ACC_TOPHAT, ACC_CROWN, ACC_COUNT };
static const uint16_t ACC_PRICE[ACC_COUNT] = { 15, 15, 25, 30, 40, 80 };
// farm harvest: every morning (from HARVEST_FROM_MIN) one point for every
// HARVEST_PER companions stored, at most HARVEST_MAX; and sometimes a candy
// or a medicine. Little on purpose: points are earned mostly with chess.
#define HARVEST_PER 5
#define HARVEST_MAX 3
#define HARVEST_FROM_MIN (7 * 60)
// at night it goes to sleep by itself if nobody turns off its light (and wakes up in the morning)
#define NIGHT_SLEEP_MIN (23 * 60)
#define NIGHT_WAKE_MIN (7 * 60)

// An individual frozen on the farm: everything that's ITS OWN (species, genes,
// state, age...). The player's things (streak, pokedex, records) don't go here.
// Written as is to the SD card (/farm/fNNNN.bin); PET_REC_VER changes if
// the structure changes.
#define PET_REC_VER 5  // 2: + bornEpoch, 3: + farmEpoch, 4: + evolutions, 5: + megaUntil
struct PetRec {
  uint8_t ver;
  uint8_t shiny, fullness, joy, energy, hygiene, poops, weight;
  int16_t speciesId;
  uint8_t geneAtk, geneDef, geneSpe, trAtk, trDef, trSpe;
  uint8_t nature, careMistakes, bond, sick;  // nature: v2 (in v1 it was the favourite berry)
  uint16_t sickMinutes, medals, evoDeclinedLv;
  uint32_t ageMinutes, farDeclinedAge;
  char nick[12];
  uint32_t bornEpoch;  // v2
  uint32_t farmEpoch;  // v3: local time it entered the farm (0 = unknown)
  uint8_t evoCount, evoBoost;  // v4: times it has evolved; potion taken
  uint8_t fruitCnt, fruitDay8;  // today's fruits on the farm (day % 256); formerly padding at 0
  uint32_t megaUntil;  // v5: local time the mega form ends
};
#define PET_REC_V1_SIZE offsetof(PetRec, bornEpoch)
#define PET_REC_V2_SIZE offsetof(PetRec, farmEpoch)
#define PET_REC_V3_SIZE offsetof(PetRec, evoCount)
#define PET_REC_V4_SIZE offsetof(PetRec, megaUntil)

bool recIsMega(const PetRec &r, uint32_t now);

// On the farm it also grows, healthy, but FARM_GROWTH_DIV times slower than
// when raised by the player (and without evolving: the player sees that on taking it out).
#define FARM_GROWTH_DIV 10
// age (minutes) of a farm one at local time `now`
static inline uint32_t farmAge(uint32_t ageMinutes, uint32_t farmEpoch, uint32_t now) {
  return ageMinutes + ((farmEpoch && now > farmEpoch) ? (now - farmEpoch) / 60 / FARM_GROWTH_DIV : 0);
}
// level of an individual (species, times it has evolved and age in game minutes): the
// companion's and the farm's. The stage is the individual's, not the species': a
// Pikachu or a Snorlax that hatch from the egg start at 1 even if they have an earlier form
uint16_t levelOf(int16_t dex, uint8_t evoCount, uint32_t ageMinutes);
// first age with that level (UINT32_MAX if it doesn't get there in 60 days)
uint32_t ageForLevel(int16_t dex, uint8_t evoCount, uint16_t level);

// a page of the memory album: how each companion ended (SD /memoir.bin)
#define MEM_REC_VER 1
struct MemRec {
  uint8_t ver, endType, shiny, bond;  // endType: CER_FAREWELL / RUNAWAY / RELEASE / COLLECT
  int16_t speciesId;
  uint16_t level, medals;
  uint32_t bornEpoch, endEpoch;        // local time; 0 = unknown
  char nick[12];
};

enum PetMood : uint8_t { MOOD_HAPPY, MOOD_SAD, MOOD_EATING, MOOD_SLEEPING };
enum : uint8_t { FOOD_BERRY = 0, FOOD_CANDY, FOOD_PILL };

// the individual's medals (bitmask). Bit 3 was the favourite-berry one, which
// no longer exists: it isn't reused, so that a card saved before (NVS or
// farm) doesn't show up with a new medal it didn't win; it's cleared on load.
enum : uint16_t {
  MED_LV10 = 1 << 0, MED_LV20 = 1 << 1, MED_LV30 = 1 << 2,  // 20 and 30: formerly 25 and 50 (level at 1/h)
  MED_RETIRED = 1 << 3, MED_STREAK7 = 1 << 4, MED_BOND = 1 << 5,
  MED_FINAL = 1 << 6, MED_FIT = 1 << 7,
  MED_CURED = 1 << 8,      // cured with medicine
  MED_SHINY = 1 << 9,      // shiny companion
  MED_LEGEND = 1 << 10,    // legendary companion
  MED_STRONG = 1 << 11,    // strength training (potions) >= MED_TRAIN_MIN
  MED_SWIFT = 1 << 12,     // speed training (potions) >= MED_TRAIN_MIN
  MED_STREAK30 = 1 << 13,  // 30-day streak
  MED_CHESS = 1 << 14,     // chess win synced while it was the companion
  MED_RECORD = 1 << 15,    // chess record (rating, tactics or rush) while it was the companion
};
#define MED_COUNT 15       // on the card (without the retired one)
#define MED_TRAIN_MIN 50
// medal i on the card (0..MED_COUNT-1) -> its bit (skips the retired one)
static inline uint16_t medalBit(int i) { return (uint16_t)(1u << (i < 3 ? i : i + 1)); }

class Pet {
public:
  // Stats 0..100
  uint8_t fullness = 80;  // food
  uint8_t joy = 80;       // happiness
  uint8_t energy = 80;    // energy
  uint8_t hygiene = 100;  // cleanliness
  uint8_t poops = 0;      // poops on screen (max 3)
  uint8_t weight = 0;     // 0-100: candy makes it fat, over time it burns off
  // genes (90-110%, rolled on hatching) and training (0-100)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  bool shiny = false;       // rare colour variant (drawn in the egg)
  uint32_t ageMinutes = 0;
  int16_t speciesId = -1;      // Pokedex number (1-PET_DEX_MAX), -1 = egg
  int16_t prevSpeciesId = -1;  // for the evolution animation
  uint8_t careMistakes = 0;   // care mistakes: each one delays evolution by 1 level
  bool sleeping = false;
  // sickness: comes from poor care (poops, overweight, some need
  // very low) and is cured with a medicine. Uncured, every SICK_MISTAKE_MIN
  // awake counts as a care mistake.
  bool sick = false;
  uint16_t sickMinutes = 0;
  // farm: species stored there (the sketch fills them in when reading the SD card).
  // They neither hatch from an egg nor are evolution targets while they're there.
  uint8_t farmReg[PET_DEX_BYTES] = { 0 };
  // favourites (issue #17, the heart on the farm card): per species and the player's, so
  // they stay even if it goes in and out of the farm. They come first when choosing (gyms, leisure)
  uint8_t favReg[PET_DEX_BYTES] = { 0 };
  bool fromFarm = false;  // the current companion is one from the farm (taken out)
  // no companion: after an ending no egg appears by itself; one from the
  // bag has to be opened (or one taken off the farm). speciesId stays at -1, so isEgg()
  // is true and every action stays blocked as with the egg.
  bool vacant = false;
  int32_t points = START_POINTS;
  uint16_t bag[ITEM_COUNT] = { 0 };
  uint16_t regionDone = 0;    // regions with a complete pokedex (bit r, regions.h order)
  bool easyRegions = false;   // easy regions (Wi-Fi portal checkbox): setEasyRegions
  uint16_t regionEggs = 0;    // unopened shiny legendary region eggs (bit r)
  uint8_t regionJustDone = 0; // region just completed + 1 (to celebrate it)
  uint32_t bornEpoch = 0;     // local time it hatched (0 = unknown)
  // today's steps (the player's) and what has already been given for them
  uint32_t stepsToday = 0, stepsDay = 0;
  uint8_t stepPts = 0;
  bool stepJoy = false;
  uint8_t nature = NAT_EASY;  // the individual's
  uint8_t evoCount = 0;       // times this individual has evolved
  bool evoBoost = false;      // took the evolution potion: can evolve now
  uint8_t accOwned = 0;       // accessories bought (bit ACC_*)
  uint8_t accWorn = 0;        // the one being worn + 1 (0 = none)
  bool autoSlept = false;     // fell asleep by itself at night (wakes up by itself in the morning)
  uint32_t harvestDay = 0;    // last farm harvest day
  // lifetime (the player's), for the statistics page
  uint16_t raisedCount = 0;   // companions hatched
  uint32_t stepsTotal = 0;    // all-time steps
  uint32_t chessPtsTotal = 0; // points earned with chess
  // leisure (fun.ino): garden (time each plot was planted, 0 = empty; watered: bit p),
  // expedition (return time and who went), the companion's fruits today and today's chess
  uint32_t plotAt[GARDEN_PLOTS] = {};
  uint8_t plotWet = 0;
  uint32_t questEnd = 0;
  int16_t questDex = 0;
  uint16_t fruitDay = 0;
  uint8_t fruitCnt = 0;
  uint16_t chessDay = 0, chessWinDay = 0;  // day (today()) chess was played / won
  uint32_t chessSeen = 0;                  // chessPtsTotal already seen (if it rises, a game was played)
  uint32_t funFinds = 0;                   // things found in leisure, all-time (statistics)
  PtsWeek ptNow = {}, ptLast = {};         // points book: this week and the previous one
  uint16_t hockeyDay = 0, hockeyMin = 0;   // hockey: day and today's minutes
  uint8_t hockeyPts = 0;                   // and the points already given today for them
  uint16_t rewardDay = 0;                  // home reward: day
  uint8_t rewardPts = 0;                   // and the points already given that day (stays at 255)
  uint16_t pgoDay = 0;                     // Pokemon GO Plus: day
  uint16_t pgoCatch = 0, pgoSpin = 0, pgoFled = 0;  // today's counts since it was turned on/off
  uint16_t pgoActs = 0;                    // today's catches + spins, for the points (the toggle keeps it)
  uint8_t pgoPts = 0, pgoItems = 0;        // points and items already given today
  bool ptReport = false;                   // there's a summary of last week to show
  // for the animation: what it ate last (FOOD_*) and how many times it has played
  uint8_t lastFood = 0;
  uint16_t playSeq = 0;
  uint32_t lastSeenEpoch = 0;   // last RTC time seen (for offline progression)
  uint8_t ceremony = CER_NONE;  // farewell/run-away/release in progress
  uint8_t lastEnd = CER_NONE;   // how the previous one ended (affects the egg)
  // Pokedex as bits. Grows without migration: getBytes() of a shorter saved
  // blob (the 19 bytes from when there were 151) copies it and leaves the rest at 0.
  uint8_t dexReg[PET_DEX_BYTES] = { 0 };       // pokedex of those raised
  uint8_t dexShinyReg[PET_DEX_BYTES] = { 0 };  // raised in their shiny version
  // raised by a friend (Meet, friend_play.ino): just a mark in the pokedex. They don't count as
  // raised: they neither open regions nor give the region reward
  uint8_t dexFriend[PET_DEX_BYTES] = { 0 };
  // daily care streak (the player's: persists across raisings)
  uint16_t streak = 0, bestStreak = 0;
  uint32_t lastCareDay = 0;
  // bond (the pet's: rises slowly with care, resets when another hatches)
  uint8_t bond = 0;
  char nick[12] = "";    // nickname (empty = species name)
  // medals: the individual's + a running total across all raisings
  uint16_t medals = 0, totalMedals = 0;
  uint16_t newMedal = 0;   // just earned, to celebrate
  uint16_t lastMilestone = 0;  // streak milestone already celebrated

  void begin();                 // loads state from NVS (or creates the first egg)
  void update(uint32_t nowMs);  // call on every loop()

  // Actions (touch buttons)
  void feed();              // berry (the only free food)
  void feedCandy();
  void giveMedicine();  // cures the sickness with one from the bag (healthy: doesn't use one)
  bool buy(uint8_t item);      // pays and puts it in the bag
  bool usePotion(uint8_t item);  // ITEM_POTION_STR / _SPD / _END: +POTION_GAIN
  bool useMint();                // another random nature, never the same one (asleep is fine too)
  bool useShinyCandy();          // turns shiny now (and into the shiny pokedex); not if it already is
  bool hatchEgg(uint8_t kind);   // no companion: opens an egg from the bag
  bool hatchRegionEgg();         // no companion: opens a region egg (the lowest region's)
  // evolution potion: if it still needs time to evolve, now it can. It's
  // not used up if it's no help (doesn't evolve, already can, or already took it)
  bool useEvoPotion();
  uint32_t evoAgeNeeded() const;  // age (min) for the next evolution, with care mistakes
  bool showRegionDone() const { return timeLeft(regionUntil) > 0; }
  void dbgRegionBanner(int r) { regionJustDone = r + 1; regionUntil = millis() + 6000; }  // REGTEST console
  void checkRegionOf(int16_t dex);  // is its region complete? (on registering; the REGTEST console)
  // Regions open in order: the next one when every species that can hatch from
  // an egg (common and rare) of the previous one is registered, or, with
  // easy regions, any EASY_REGION_REG species from it (issue #13). Eggs
  // only bring species from the open regions.
  bool regionHatchDone(int r) const;
  uint8_t unlockedRegions() const;  // 1..REGION_COUNT (region 0 is always open)
  void setEasyRegions(bool on);     // when turned off, what was already open stays open
  void setWeather(uint8_t pw) { weather = pw; }
  int8_t weatherFeel() const;  // +1 likes the weather, -1 doesn't (or is cold), 0 doesn't care
  bool feelsCold() const { return weather == PW_SNOW && weatherFeel() < 0; }
  void addSteps(uint32_t n);   // new steps (0: only changes the day if due)
  // today's steps according to the phone: only those beyond the board's count
  void phoneSteps(uint32_t n);
  bool takeStepBonus();        // just reached ten thousand: true once, to show it
  // mega evolution: uses a stone (MEGA_OK) or says why not (MEGA_*, without using it)
  uint8_t useMegaStone();
  bool canMega() const;  // the companion has a mega evolution (otherwise the stone shows greyed out)
  bool isMega() const { return megaUntil && lastSeenEpoch < megaUntil; }
  bool takeMegaChange(bool &on);  // mega evolution started (on) or ended: once, to show it
  bool grantSportsStone();        // reward for a won event: a stone, at most one a day
  uint8_t grassReady() const;      // the grass reward available now (GRASS_*), the most valuable
  // gyms (gym.h): 8 per region, in order, only in open regions, one attempt a day
  // each; the region's league with the 8 badges
  bool hasBadge(uint8_t region, uint8_t gym) const { return region < 9 && gym < 8 && (badges[region] >> gym) & 1; }
  uint8_t badgeCount(uint8_t region) const { return region < 9 ? __builtin_popcount(badges[region]) : 0; }
  uint16_t totalBadges() const;
  uint8_t leagueTitles() const;  // leagues won (statistics)
  bool gymOpen(uint8_t region, uint8_t gym) const;
  bool startGym(uint8_t region, uint8_t gym);          // uses today's attempt (false: not possible)
  bool winGym(uint8_t region, uint8_t gym, uint8_t &item);  // new badge (and a gift in item, or 0xFF)
  bool gymTriedToday(uint8_t r, uint8_t k) const { return r < 9 && k < 8 && gymTry[r * 8 + k] == (uint16_t)today(); }
  bool leagueTriedToday(uint8_t r) const { return r < 9 && leagueTry[r] == (uint16_t)today(); }
  bool leagueOpen(uint8_t region) const { return region < unlockedRegions() && badgeCount(region) == 8; }
  bool leagueChampion(uint8_t region) const { return region < 9 && (leagueWon >> region) & 1; }
  bool startLeague(uint8_t region);
  bool winLeague(uint8_t region);  // champion for the first time: legendary egg and shiny charm
  uint8_t collectGrass(GrassPrize &g);  // picks it up: into the bag; returns which it was (GRASS_NONE: nothing)
  uint32_t megaUntil = 0;         // epoch it goes back to its form (0 = not mega)
  bool takeMemoir(MemRec &r);  // the last ending, once, to save it in the album
  bool buyAccessory(uint8_t a);   // pays and keeps it (already bought: false)
  void wearAccessory(uint8_t a);  // put it on; if it was already wearing it, take it off
  // every few seconds: minute of the local day and whether it's gone a while without being touched
  void nightCheck(int minuteOfDay, bool idle);
  // today's harvest (once a day, from 7): pts and item (0xFF = none);
  // true if something was brought
  bool farmHarvest(int farmCount, uint8_t &pts, uint8_t &item);
  static bool isNightMinute(int m) { return m >= NIGHT_SLEEP_MIN || m < NIGHT_WAKE_MIN; }
  void addPoints(int32_t n);              // points from something else (console...): into the book as PT_OTHER
  void earn(int32_t n, uint8_t src);      // earns points and records them in the book (PT_CHESS, PT_STEPS...)
  void ptRoll();                          // moves the book to a new week if due
  uint8_t hockey(uint16_t min);           // hockey practice minutes: the points it gives now
  uint8_t reward(uint8_t pts);            // home reward (a parent's Shortcut): the points it actually gives
  // Pokemon GO Plus: a catch, flee or stop (PGP_EV_*); the points it gives now and in
  // item the item the stop brought (0xFF = none). Anything else does nothing
  uint8_t pgoEvent(uint8_t ev, uint8_t &item);
  void pgoRollDay();                      // moves today's count to a new day if due
  void pgoResetCounts();                  // Go Plus turned on or off: caught/spun/fled back to 0
  // chess sync: medals for the companion that was present
  void chessMedals(uint16_t wins, bool record);
  // leisure (fun.ino / fun.h)
  uint8_t chessLuck() const;            // LUCK_*: chess was played / won today
  bool spend(uint16_t pts);             // pays (false: not enough)
  void give(uint8_t item, uint16_t n);  // into the bag (shards combine into stones)
  uint8_t eatFruit(uint8_t item);       // FRUIT_*: raised / only filled (daily cap) / already maxed
  bool eatFish();
  bool usePearl();
  void funDone();                       // the companion did a leisure activity: tires it a bit and cheers it up
  bool questAway() const {              // the companion is on an expedition
    return questEnd && questDex == speciesId && !vacant && lastSeenEpoch < questEnd;
  }
  uint16_t dayNow() const { return (uint16_t)today(); }

  // battle stats: real gen 1 base x genes + level + training
  uint16_t atkStat() const;
  uint16_t defStat() const;
  uint16_t speStat() const;
  // effect of each stat, in %
  uint8_t staminaPct() const { return trAtk / 2; }
  uint8_t vitalityPct() const { return trSpe / 2; }
  uint8_t resistPct() const { return (uint8_t)(trDef * 6 / 10); }
  void play();
  void sportsDone(bool won);  // finished a sports event: tires it a bit and cheers it up (more if it wins)
  void toggleLight();  // sleep / wake
  // screen turned off with the PWR button: it goes to sleep; when turned on it wakes, but
  // only if it fell asleep because of that (if it was already asleep, it stays asleep)
  void screenNap(bool screenOff);
  void clean();
  void caress();  // touch the pet
  void stroke();  // stroke it (swiping a finger from side to side): it likes it more
  void pester();  // too many tickles: it gets a bit overwhelmed
  // what it does by itself (a life of its own): a short nap gives it some energy and
  // playing alone some mood
  void selfRest();
  void selfPlay();
  // took a medicine from the bag by itself: true once, to show it
  bool takeSelfMed();
  // the sketch: with USB and left unattended for a while, it looks after itself (up to half)
  void setGuardian(bool on) { guardian = on; }
  void eggTap();  // tap the egg: 3 taps and it hatches
  void newEgg(uint8_t kind = EGG_COMMON);  // new egg (the first: starter choice)
  void release();  // release (long press + confirm)
  void syncClock(uint32_t nowEpoch);  // applies the time elapsed while off
  void setClock(uint32_t nowEpoch);   // sets the time without applying progression
  void startFarewell();  // also usable from the serial console (BYE)
  void startRunaway();   // also usable from the serial console (RUN)
  void startCollect();   // goes to the farm (the sketch already saved its PetRec)
  void exportRec(PetRec &r) const;   // the current individual, to save it
  void importRec(const PetRec &r);   // take one off the farm as the companion
  // registers a species in the pokedex: one that isn't the companion (trade), with its shiny
  void registerSpecies(int16_t dex, bool sh);
  // the farm just read from the SD card (farmReg; farmShiny: the shinies, a bit per species): a restored
  // backup may be older than it. Its species go into the Pokedex and an egg that
  // carried one of them changes species. A freshly started save isn't touched
  void farmLoaded(const uint8_t *farmShiny);
  // issue #22: pasa a la granja antes de restaurar (born: nacimiento del de la copia; 0 = no se sabe)
  bool keepOnRestore(int16_t backupSpecies, uint32_t backupBorn = 0) const;
  bool inFarm(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (farmReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  // uno por especie (issue #20): ya tiene uno en la granja, de compañero o dentro del huevo (lo que saldra).
  // Lo que llega de fuera (un intercambio) mira esto: si no, el compañero o el huevo quedaban repetidos
  bool ownsSpecies(int16_t dex) const {
    if (inFarm(dex)) return true;
    if (vacant || starterPick || dex < 1) return false;
    return isEgg() ? eggTarget == dex : speciesId == dex;
  }
  bool isFav(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (favReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  void setFav(int16_t dex, bool on);  // sets or removes the heart (saved when due)

  bool isEgg() const { return speciesId < 0; }
  // can one be taken off the farm? Not with an egg; with no companion (empty slot, after a
  // farewell) yes: it's one of the two ways out of the empty slot
  bool canTakeFromFarm() const { return vacant || !isEgg(); }
  uint8_t eggCracks() const { return eggTaps; }
  bool eating() const { return timeLeft(eatUntil) > 0; }
  bool showHeart() const { return timeLeft(heartUntil) > 0; }
  bool evolving() const { return timeLeft(evolveUntil) > 0; }
  float evolveT() const {     // evolution animation progress 0..1
    return 1.0f - (float)timeLeft(evolveUntil) / (float)EVOLVE_ANIM_MS;
  }
  bool canEvolveNow() const;  // evolution conditions met (ready)
  uint8_t evoBlock() const;   // EVO_OK or why it can't evolve now (the card says)
  void evolve();              // triggers the transformation (called by a user tap)
  bool canFarewellNow() const;  // final form + 7 days: ready to say goodbye (button)
  bool canRunawayNow() const;   // total neglect 1h: ready to run away (sad button)
  // the user decides in a dialog; "keep/stay together" postpones and offers again later
  bool wantEvolveButton() const { return canEvolveNow() && level() > evoDeclinedLv; }
  bool wantFarewellButton() const { return canFarewellNow() && ageMinutes >= farDeclinedAge; }
  void declineEvolve() { evoDeclinedLv = level(); }              // offers again on levelling up
  void declineFarewell() { farDeclinedAge = ageMinutes + 1440; } // offers again in 1 day
  // first game: the player chooses a starter (Bulbasaur/Charmander/Squirtle)
  bool awaitingStarter() const { return starterPick; }
  void chooseStarter(int16_t dex) { eggTarget = dex; starterPick = false; save(); }
  void factoryReset() { prefs.clear(); }  // erases NVS (test: serial command WIPE)
  // new game from the setup page: erases the save but keeps the device settings that share its namespace.
  // The game in RAM is still the old one: restart without saving anything else
  bool eraseSave();
  void dbgRunawayReady() { fullness = joy = energy = hygiene = 0; neglectTicks = RUNAWAY_TICKS; }  // test
  void dbgHeal() {  // HEAL console: everything to max
    fullness = joy = energy = hygiene = 100;
    poops = 0;
    sick = false;
    sickMinutes = 0;
    neglectTicks = 0;
    save();
  }
  void dbgSetMistakes(uint8_t n) { careMistakes = n; save(); }  // MISTAKES n console
  void dbgSetBond(uint8_t n) { bond = n > 100 ? 100 : n; save(); }  // BOND n console
  void dbgNeeds(int f, int j, int e, int h) {  // NEEDS console
    fullness = clamp100(f); joy = clamp100(j); energy = clamp100(e); hygiene = clamp100(h);
    save();
  }
  // its species and age's level, but never below the one it had when evolving (lvFloor:
  // evolving late into a slow stage, like Caterpie -> Metapod, would lower it)
  uint16_t level() const {
    uint16_t lv = levelOf(speciesId, evoCount, ageMinutes);
    return lv < lvFloor ? lvFloor : lv;
  }
  void levelSpan(uint32_t &into, uint32_t &span) const;  // minutes into the level and how long it lasts
  bool isRegistered(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (dexReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isFriendSeen(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (dexFriend[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  void addFriendDex(const uint8_t *bits, size_t n);  // what a friend has raised (added)
  void friendPlay();  // played with a friend (the first time that day with them): mood and bond
  bool isShinyRegistered(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (dexShinyReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  uint8_t eggRarity() const;       // rarity of the current egg (without revealing the species)
  int16_t pickEggSpecies(uint8_t kind = EGG_COMMON);  // public to simulate rolls (EGGS)
  uint8_t lowestStat() const { return min(min(fullness, joy), min(energy, hygiene)); }
  PetMood mood() const;
  // progress of the farewell/run-away ceremony, 0..1 (to animate it)
  float ceremonyT() const {
    if (ceremony == CER_NONE) return 0.0f;
    return 1.0f - (float)timeLeft(ceremonyUntil) / (float)CEREMONY_MS;
  }

  // streak / bond / medals / name
  void rename(const char *name);
  bool hasMedal(uint16_t m) const { return medals & m; }
  bool showMedal() const { return timeLeft(medalUntil) > 0; }
  bool showMilestone() const { return timeLeft(milestoneUntil) > 0; }
  int careBonus() const;  // egg improvement from streak + bond

  // deferred periodic save: tick() marks it pending and the loop writes it
  // when the screen is dimmed/off (writing to flash freezes
  // both cores for ~1s: this way it isn't seen and doesn't cut the touch)
  bool savePending() const { return pendingSave; }
  void markDirty() { pendingSave = true; }  // changed from outside (leisure): save when due
  // last real time persisted; used to reseed an RTC that lost the time
  uint32_t savedEpoch() { return prefs.getUInt("seen", 0); }
  void flushSave();

private:
  Preferences prefs;
  uint32_t lastTick = 0;
  uint32_t eatUntil = 0;
  uint32_t heartUntil = 0;
  uint32_t evolveUntil = 0;
  int16_t eggTarget = 1;       // hidden dex number that will hatch from the egg
  bool eggShiny = false;       // surprise drawn when the egg was created
  uint8_t eggTaps = 0;
  uint8_t mistakeCooldown = 0;
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // periodic save waiting to be written
  bool napping = false;         // asleep because the screen was turned off (screenNap)
  uint16_t evoDeclinedLv = 0;   // "keep form": don't offer evolution until levelling up
  uint32_t farDeclinedAge = 0;  // "stay together": don't offer farewell until this age
  bool starterPick = false;     // first game: waiting for the player to pick a starter
  uint8_t neglectTicks = 0;
  uint16_t goodTicks = 0;  // well-cared-for streak: forges DEF (saved)
  uint16_t lvFloor = 0;    // level at the last evolution: the level doesn't drop below it (saved)
  uint8_t regionsOpen = 1; // regions open when easy mode was turned off: they don't close again (saved)
  void forgeEndurance();   // one more minute of streak (or it breaks if something drops below 40)
  uint32_t ceremonyUntil = 0;
  uint8_t bondToday = 0;       // daily cap on bond increase
  uint32_t medalUntil = 0;     // medal celebration on screen
  uint32_t milestoneUntil = 0; // streak milestone celebration
  uint32_t regionUntil = 0;    // completed region celebration
  bool selfMed = false;        // cured itself with one from the bag
  bool stepBonus = false;      // ten-thousand-steps reward, not shown yet
  uint8_t megaEvent = 0;       // 1 mega evolution started, 2 ended (not shown yet)
  uint32_t stoneDay = 0;       // day (today()) of the last stone won in the events
  uint32_t grassDay = 0, grassWeek = 0, grassMonth = 0;  // last grass reward collected of each kind
  uint8_t badges[9] = {};       // gym badges: one bit per gym in each region
  uint16_t leagueWon = 0;       // leagues won: one bit per region
  uint16_t gymTry[72] = {};     // day (today()) of the last attempt at each gym
  uint16_t leagueTry[9] = {};
  bool guardian = false;       // looks after itself (see setGuardian); so it doesn't get sick
  void autoCare();
  uint8_t weather = PW_NONE;
  bool memoPending = false;
  MemRec memo;
  void noteEnding(uint8_t how);  // records the ending for the album

  uint32_t today() const { return lastSeenEpoch ? lastSeenEpoch / 86400 : 0; }
  void registerCare();   // first care of the day: streak + bond
  void becomeVacant();   // after an ending: no companion until an egg is opened
  void addBond(uint8_t amt);
  void checkMedals(uint16_t earned = 0);  // earned: medals from an event (cure, chess)
  void tick();
  void hatch();
  void registerSpecies(int16_t dex);
  void save();
  void load();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};

// selection lists (gyms, leisure): candidate i is of species dex[i]. Leaves in
// order[0..n-1] the candidates' indices, favourites first and each group in its
// order; returns n
int favFirst(const Pet &p, const int16_t *dex, int n, int *order);
