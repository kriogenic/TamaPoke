#pragma once
#include <Arduino.h>

// Supported languages. The Latin ones use Arduino_GFX's 5x7 font, a full CP437
// table (256 glyphs), so accents, diaereses and n-tildes ARE available: they go as
// a single octal byte (\240 a, \244 n~, \202 e, \204 a"...), never as UTF-8,
// because the UI centres with strlen(t)*6 and a two-byte character would throw it off.
// Not in CP437: accented capitals except E (\220), nor Portuguese a~/o~.
// Chinese, Japanese and Korean use UTF-8 with a U8g2 font (zhfont.h).
// EN = 0 and ZH = 1 don't move: that's what is already saved in NVS ("lang2").
enum Lang : uint8_t { LANG_EN = 0, LANG_ZH = 1, LANG_ES, LANG_FR, LANG_DE, LANG_IT,
                      LANG_PT, LANG_JA, LANG_KO, LANG_COUNT };
// languages that need a U8g2 font and UTF-8 text instead of the CP437 table
#define LANG_IS_CJK(l) ((l) == LANG_ZH || (l) == LANG_JA || (l) == LANG_KO)
// default language (new board or erased NVS): English. The web installer is
// used by people abroad; a board that already chose a language has it in NVS ("lang2").
#define LANG_DEFAULT LANG_EN

extern Lang gLang;  // active language (defined in i18n.cpp)
// short dates: Europeans put the day first (3/12 = 3 December); EN, ZH, JA and KO the month
static inline bool langDayFirst() { return gLang >= LANG_ES && gLang <= LANG_PT; }

// String IDs. The order must match the STRINGS table in i18n.cpp.
enum StrId : uint16_t {  // more than 256 strings
  // pet status (statusMsg)
  S_EVOLVING, S_EATING, S_LIKES, S_HUNGRY, S_NEEDS_BATH,
  S_EXHAUSTED, S_SAD, S_CHUBBY, S_IS_SHINY, S_HAPPY,
  // farewell ceremonies
  S_FAREWELL, S_RUNAWAY, S_GOODBYE,
  // egg
  S_EGG_HDR, S_EGG_LEGEND, S_EGG_RARE, S_EGG_TOUCH, S_EGG_MOVES, S_EGG_ALMOST,
  // shared formats
  S_POKEDEX_FMT,   // "POKEDEX %u/1025"
  S_NAME_FMT,      // "%s%s Nv.%u"
  // release dialog
  S_RELEASE_FMT, S_YES, S_NO,
  // clock / settings
  S_SET_TIME, S_CLOCK_CANCEL, S_LANG_LABEL,  // the first is the settings title
  // celebration
  S_MEDAL_BANNER, S_GREAT, S_STREAK_DAYS_FMT,
  // card: profile
  S_STREAK_FMT, S_VIN,
  S_INFO_FMT, S_RENAME_HINT,  // info: age in days
  // card: battle
  S_BATTLE, S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT,
  // card: medals
  S_MEDALS_FMT, S_BACK,
  // keyboard and gallery
  S_NAME, S_DETAIL_BACK,
  // bars
  S_BAR_FOOD, S_BAR_JOY, S_BAR_ENE, S_BAR_HYG,
  // card: progress page
  S_PROGRESS, S_LVL_FMT, S_NEXT_LVL_FMT, S_EVO_LABEL, S_FINAL_FORM,
  S_EVO_READY, S_EVO_BLOCKED, S_EVO_IN_FMT, S_MISTAKES_FMT,
  // sound switch (settings)
  S_SND_ON, S_SND_OFF,
  S_EVO_TAP,        // evolve button text
  S_FAREWELL_BTN,   // farewell button text (includes the name: "%s ...")
  S_RUNAWAY_BTN,    // run-away-from-neglect button text (sad ending)
  // decision dialogs (evolve/keep, say goodbye/stay together)
  S_EVO_Q, S_EVO_KEEP, S_FAR_Q, S_FAR_GO, S_FAR_STAY,
  S_CHOOSE_STARTER,  // title of the starter choice (first time)
  S_NO_SPRITES, S_LOAD_SPRITES,  // notice when the sprite is missing from the SD card
  S_SICK,          // sick (status bar)
  // farm
  S_COLLECT, S_RELEASE, S_FARM_FMT, S_FARM_EMPTY, S_SWAP, S_HATCH_FIRST, S_TO_FARM,
  S_NEED_SD,
  // pokedex regions (gen 1-9, in the order of REGIONS in regions.h)
  S_REGION_1, S_REGION_2, S_REGION_3, S_REGION_4, S_REGION_5, S_REGION_6, S_REGION_7,
  S_REGION_8, S_REGION_9,
  // shop and bag (order of ITEM_* in pet.h for the names)
  S_SHOP_FMT, S_BAG,
  S_ITEM_CANDY, S_ITEM_MEDICINE, S_ITEM_POTION_STR, S_ITEM_POTION_SPD, S_ITEM_SHINY_CHARM,
  S_ITEM_EGG_COMMON, S_ITEM_EGG_RARE, S_ITEM_EGG_LEGEND,
  S_BOUGHT, S_NO_POINTS, S_NONE_LEFT, S_USED, S_MAXED, S_NOT_SICK, S_CHARM_AUTO,
  S_EGG_NEED_EMPTY, S_NO_PARTNER, S_PICK_EGG, S_GO_SHOP,
  // chess summary (what it won yesterday)
  S_REPORT_FMT, S_REPORT_PTS_FMT, S_REPORT_BEST,
  // wi-fi and sync
  S_WIFI_SETUP, S_WIFI_HINT1, S_WIFI_HINT2, S_WIFI_SAVED, S_SYNCING, S_SYNC_FAIL,
  // holidays: greeting in the header (order of HOL_* in holiday.h, from HOL_NEWYEAR)
  S_HOL_NEWYEAR, S_HOL_CNY, S_HOL_LANTERN, S_HOL_VALENTINE, S_HOL_EASTER, S_HOL_MOTHER,
  S_HOL_DRAGONBOAT, S_HOL_FATHER, S_HOL_CANADA, S_HOL_MIDAUTUMN, S_HOL_THANKSGIVING,
  S_HOL_HALLOWEEN, S_HOL_CHRISTMAS, S_HOL_BIRTHDAY,
  // pokedex of a completed region
  S_REGION_DONE_FMT, S_REGION_REWARD_FMT, S_ITEM_EGG_REGION,
  // the weather outside (header)
  S_WX_LIKE_RAIN, S_WX_HATE_RAIN, S_WX_LIKE_SNOW, S_WX_COLD, S_WX_LIKE_SUN,
  // today's steps (card)
  S_STEPS_FMT,
  // memory album (on the farm) and how each one ended (order of CER_FAREWELL..CER_COLLECT)
  S_ALBUM, S_ALBUM_FMT, S_ALBUM_EMPTY,
  S_END_FAREWELL, S_END_RUNAWAY, S_END_RELEASE, S_END_FARM,
  // nature (order of NAT_* in pet.h)
  S_NAT_EASY, S_NAT_GLUTTON, S_NAT_PLAYFUL, S_NAT_TIDY, S_NAT_LAZY,
  // speech bubbles: what the companion says now and then
  S_SAY_MORNING, S_SAY_NIGHT, S_SAY_HUNGRY, S_SAY_DIRTY, S_SAY_BORED, S_SAY_TIRED,
  S_SAY_CHESS_WIN_FMT, S_SAY_CHESS_PLAYED, S_SAY_LOVE, S_SAY_HI,
  S_SAY_GLUTTON, S_SAY_PLAYFUL, S_SAY_TIDY, S_SAY_LAZY, S_SAY_EASY,
  // accessories (order of ACC_* in pet.h) and their shop page
  S_ACC_BOW, S_ACC_FLOWER, S_ACC_CAP, S_ACC_WITCH, S_ACC_TOPHAT, S_ACC_CROWN,
  S_ACCESSORIES, S_OWNED, S_WEARING, S_PUT_ON, S_TAKE_OFF,
  // farm visit
  S_VISIT_FMT,
  // backup (settings)
  S_NO_BACKUP, S_RESTORE_Q, S_RESTORING,
  // petting, farm harvest
  S_SAY_STROKE, S_HARVEST, S_HARVEST_PTS_FMT,
  // gestures: head, belly, tickles, fed up, spin
  S_SAY_HEAD, S_SAY_BELLY, S_SAY_TICKLE, S_SAY_ANNOYED, S_SAY_SPIN,
  // a life of its own: eating, playing, stretching, medicine on its own
  S_SAY_YUM, S_SAY_FUN, S_SAY_STRETCH, S_SAY_SELFMED,
  // evolution potion (shop and bag)
  S_ITEM_POTION_EVO, S_CANT_USE,
  // regions that unlock in order (pokedex)
  S_REGION_LOCKED, S_UNLOCK_HINT, S_REGION_UNLOCK,
  // stats: what each one does (card page)
  S_FX_STA_FMT, S_FX_VIT_FMT, S_FX_RES_FMT,
  // standby clock: date and day of the week (0 = Sunday)
  S_DATE_FMT, S_WD_0, S_WD_1, S_WD_2, S_WD_3, S_WD_4, S_WD_5, S_WD_6,
  // statistics (button in settings)
  S_STATS, S_ST_RAISED, S_ST_DEX, S_ST_SHINY, S_ST_UNLOCKED, S_ST_DONE, S_ST_STREAK, S_ST_MEDALS,
  S_ST_STEPS, S_ST_CHESS, S_ST_FARM,
  // cover of each region in the pokedex
  S_TAP_OPEN,
  // settings: sync chess now, and a notice if there was nothing new
  S_SYNC_NOW, S_SYNC_NONE,
  // the chess.com account is set in the Wi-Fi portal: hint on its screen and
  // a notice if a sync is requested without it
  S_WIFI_HINT3, S_NEED_CHESS,
  // ten thousand steps in a day: reward
  S_SAY_STEP_BONUS,
  // activities page (left of the main one): farm and sports events
  S_HUB_TITLE, S_HUB_SPORTS, S_HUB_SPORTS_HINT, S_ASLEEP, S_SWIPE_R_BACK,
  // mega evolution: the stone, the name, why it can't, and the start and end notices
  S_ITEM_MEGA_STONE, S_MEGA_NAME_FMT, S_MEGA_NO_FORM, S_MEGA_ALREADY, S_SAY_MEGA, S_SAY_MEGA_END,
  // sports day: names, what counts in each event, rivals, marks and result
  S_EV_SPRINT, S_EV_HURDLES, S_EV_SWIM, S_EV_LONGJUMP, S_EV_HIGHJUMP,
  S_HOW_SPRINT, S_HOW_HURDLES, S_HOW_SWIM, S_HOW_LONGJUMP, S_HOW_HIGHJUMP,
  S_TAP_START, S_GO, S_GOLD, S_SILVER, S_BRONZE,
  S_GOT_STONE, S_STONE_TODAY, S_SECS_FMT, S_METERS_FMT, S_VS_FMT, S_TOO_TIRED, S_YOU,
  // types with an advantage in each event, and the companion's turn
  S_BONUS_SPRINT, S_BONUS_HURDLES, S_BONUS_SWIM, S_BONUS_LONGJUMP, S_BONUS_HIGHJUMP, S_BONUS_UP_FMT, S_BONUS_DOWN_FMT,
  // grass reward: what was there goes first
  S_GRASS_FOUND,
  // statistics: code for the phone Shortcut that sends the steps
  S_ST_PHONE,
  // new events (gyms and tournament) and gyms: list, team, rounds, types
  S_EV_LIFT, S_EV_CLIMB, S_EV_DIVE, S_EV_SKATE, S_EV_TORCH, S_EV_TRAIL,
  S_HOW_LIFT, S_HOW_CLIMB, S_HOW_DIVE, S_HOW_SKATE, S_HOW_TORCH, S_HOW_TRAIL,
  S_BONUS_LIFT, S_BONUS_CLIMB, S_BONUS_DIVE, S_BONUS_SKATE, S_BONUS_TORCH, S_BONUS_TRAIL,
  S_KG_FMT, S_PTS_FMT, S_MINSEC_FMT, S_GYMS, S_GYMS_TITLE_FMT, S_BADGES_FMT,
  S_LEAGUE, S_CHAMPION, S_GYMS_HINT, S_LEAGUE_LOCKED, S_GYM_TRIED, S_GYM_NEED_BADGE,
  S_NEED_FARM2, S_ELITE, S_CHAMP_ROLE, S_CHALLENGE, S_REMATCH, S_PICK_TWO,
  S_NEXT, S_LINEUP, S_LINEUP_HINT, S_START, S_ROUND_FMT, S_ROUND_WON,
  S_ROUND_LOST, S_TAP_NEXT, S_GOT_BADGE_FMT, S_ALSO_GOT_FMT, S_GYM_LOST, S_LEAGUE_WON,
  S_LEAGUE_LOST, S_TY_NORMAL, S_TY_FIRE, S_TY_WATER, S_TY_GRASS, S_TY_ELECTRIC,
  S_TY_ICE, S_TY_FIGHTING, S_TY_POISON, S_TY_GROUND, S_TY_FLYING, S_TY_PSYCHIC,
  S_TY_BUG, S_TY_ROCK, S_TY_GHOST, S_TY_DRAGON, S_TY_DARK, S_TY_STEEL,
  S_TY_FAIRY,
  S_BADGES_TOTAL_FMT,
  // leisure (fun.ino): activities, garden, fishing, mine, expedition, items and fruits
  S_HUB_FUN, S_HUB_FUN_HINT, S_FUN_TITLE_FMT, S_FUN_GARDEN, S_FUN_FISH,
  S_FUN_MINE, S_FUN_QUEST, S_NEED_GARDEN, S_NEED_FISH, S_NEED_MINE,
  S_NEED_QUEST, S_FUN_WHO_FMT, S_PTS_COST_FMT, S_LUCK_WON, S_LUCK_PLAYED,
  S_LUCK_NONE, S_WHO_GOES, S_AWAY, S_MIN_LEFT_FMT, S_HOURS_LEFT_FMT,
  S_RIPE_FMT, S_QUEST_BACK, S_PLANT, S_WATER, S_REAP,
  S_WATERED, S_RIPE, S_TIME_UNSET, S_CAST, S_WAIT_BITE,
  S_BITE, S_GREAT_CATCH, S_SMALL_CATCH, S_DIG, S_TAP_ROCK,
  S_GO_OUT, S_BACK_IN_HOUR, S_CLAIM, S_QUEST_BUSY, S_LOOT,
  S_ITEM_FRUIT_STA, S_ITEM_FRUIT_RES, S_ITEM_FRUIT_VIT, S_ITEM_FRUIT_GOLD, S_ITEM_FISH,
  S_ITEM_PEARL, S_ITEM_SHARD, S_ITEM_EGG_WATER, S_ITEM_EGG_FOSSIL, S_FRUIT_FULL,
  S_SHARD_AUTO, S_FRUIT_STA_UP, S_FRUIT_RES_UP, S_FRUIT_VIT_UP, S_FRUIT_GOLD_UP,
  S_PEARL_HAPPY, S_FISH_YUM,
  // screen review: activities, settings, shop, pokedex, farm, gym, statistics
  S_HUB_FARM, S_FARM_SUB_FMT, S_RESTORE, S_OWN_FMT, S_GOOD_AT_FMT,
  S_BASE_FMT, S_TRAIN_FMT, S_GYM_TIP1, S_GYM_TIP2, S_ST_BADGES,
  S_ST_CHAMP, S_ST_FUN,
  S_HOURS_FMT, S_MINS_FMT,  // garden: time left on each plot (short, so it fits)
  S_BUY_FOR_FMT, S_SPEND_Q_FMT,  // confirm before spending points (shop, leisure)
  // points book (last page of the shop) and weekly summary
  S_BOOK_FMT, S_THIS_WEEK, S_BOOK_CHESS_FMT, S_BOOK_IN_FMT, S_BOOK_OUT_FMT,
  S_BOOK_LAST_FMT, S_BOOK_CHESS_TOP, S_BOOK_MORE_CHESS, S_WEEK_BANNER, S_WEEK_SUM_FMT,
  S_HOCKEY_BANNER, S_HOCKEY_FMT, S_HOCKEY_MAX_FMT,  // hockey practice from the phone
  // Meet: find another board and become friends (link_ui.ino)
  S_HUB_LINK, S_HUB_LINK_HINT, S_LINK_WAITING, S_LINK_NOBODY, S_LINK_TAP,
  S_LINK_FRIEND_OK, S_LINK_FRIEND, S_LINK_REPAIR, S_LINK_FAR, S_LINK_UPDATE,
  S_LINK_ASK_FMT, S_LINK_ASK2, S_LINK_ASKED2, S_LINK_WAIT_YES,
  S_LINK_CODE_HINT, S_LINK_DONE_FMT, S_LINK_FAIL, S_LINK_SAID_NO, S_LINK_REPAIR_Q,
  S_LINK_FULL,
  // games with a friend (friend_play.ino): menu, play, gifts, invitations, photos
  S_FR_PLAY, S_FR_PLAY_SUB, S_FR_GIFT, S_FR_GIFT_SUB, S_FR_RACE,
  S_FR_RACE_SUB, S_FR_GYM, S_FR_GYM_SUB, S_FR_PHOTO, S_FR_PHOTO_SUB_FMT,
  S_FR_OLD, S_FR_HIFIVE_HINT, S_FR_HIFIVE, S_FR_GIFT_PICK, S_FR_GIFT_EMPTY,
  S_FR_GIFT_Q, S_FR_GIFT_WAIT, S_FR_GIFT_IN_FMT, S_FR_GIFT_IN2_FMT, S_FR_GIFT_SENT,
  S_FR_GIFT_BACK, S_FR_GIFT_GOT_FMT, S_FR_RACE_IN_FMT, S_FR_GYM_IN_FMT, S_FR_GO_Q_FMT,
  S_FR_WAIT_FRIEND, S_FR_BUSY, S_FR_CANT, S_FR_GONE, S_PICK_ONE,
  S_FR_WON, S_FR_LOST, S_FR_NO_PHOTOS, S_FR_RUN, S_FR_CATCH,
  S_FR_DANCE,
  // faraway friends (mail_ui.ino): Friends page, sending and the messenger
  S_LINK_TITLE, S_HUB_FRIENDS_SUB, S_ML_READY, S_ML_NEED_MEET, S_ML_NO_FRIENDS,
  S_ML_SYNC, S_ML_SYNCING, S_ML_VISIT, S_ML_VISIT_SUB, S_ML_CARD,
  S_ML_CARD_SUB, S_ML_GIFT, S_ML_ONWAY_FMT, S_ML_PICK_MSGR, S_ML_PICK_PHRASE,
  S_ML_PICK_STICKER, S_ML_CARRIES_FMT, S_ML_SEND_Q, S_ML_VISIT_Q_FMT, S_ML_SENT,
  S_ML_FULL, S_ML_LIMIT, S_ML_FROM_CARD_FMT, S_ML_FROM_GIFT_FMT, S_ML_VISITED_FMT,
  S_ML_BACK, S_ML_TAP,
  S_PH_HELLO, S_PH_MISS, S_PH_PLAY, S_PH_TOMORROW, S_PH_MORNING, S_PH_DREAMS,
  S_PH_THANKS, S_PH_CHEER, S_PH_BIRTHDAY, S_PH_HAPPY, S_PH_CHESS, S_PH_EVOLVED,
  S_BACKUP, S_BK_SAVE, S_BK_SAVE_Q, S_BK_SAVED, S_BK_FAIL,
  S_REWARD_BANNER, S_REWARD_FMT, S_BOOK_EXTRA_FMT,
  // Growth card: why the evolve button is disabled
  S_EVO_ASLEEP, S_EVO_FARM,
  // the Wi-Fi portal's city, while looking it up
  S_PLACE_OK, S_PLACE_BAD,
  S_ITEM_POTION_END,
  S_VOL_HIGH, S_VOL_MED, S_VOL_LOW,
  S_NEXT_LVL_H_FMT,
  S_ML_NO_WIFI,  // faraway friends: without Wi-Fi configured the mail never goes out
  S_UNLOCK_EASY_HINT,  // region locked with the portal's easy regions (issue #13)
  S_ITEM_MINT,  // the shop's mint (issue #19)
  S_FARM_HAS_ONE,  // the farm keeps one per species: another of the same one doesn't fit (issue #20)
  // trading one from the farm with a friend (friend_play.ino)
  S_FR_TRADE, S_FR_TRADE_SUB, S_FR_TRADE_IN_FMT, S_FR_TRADE_GO, S_FR_TRADE_GOT_FMT, S_FR_TRADE_NO,
  S_FR_TRADE_HAS_FMT, S_FR_TRADE_SAME,
  // shiny candy from the shop (shop.ino)
  S_ITEM_SHINY_CANDY, S_SHINY_NOW_FMT, S_NO_SHINY_ART,
  // Friends' stays
  S_G_INVITE, S_G_READY, S_G_WAIT_FMT, S_G_LATE_FMT, S_G_STAYING_FMT,
  S_G_DECLINED_FMT, S_G_AGAIN_FMT, S_G_TRAVEL_FMT, S_G_AT_FMT,
  S_G_AWAY_FMT, S_G_STAY, S_G_NIGHT, S_G_WORK,
  S_G_TODAY_FMT, S_G_TOMORROW_FMT, S_G_LATER_FMT, S_G_FROM_FMT,
  S_G_ASK_FMT, S_G_INVITED_FMT, S_G_PICK, S_G_NEXT_TIME,
  S_G_GO_FMT, S_G_NEW_COMP, S_G_NEED_COMP, S_GS_WELCOME,
  S_GS_BYE, S_GS_WAIT, S_GS_BACK, S_GS_GOALS,
  S_GS_BEDS, S_GS_BRICKS,
  // Pokemon GO Plus (pgo_ui.ino); the states follow the order of PgpState (pgp.h)
  S_HUB_PGO,
  S_HUB_PGO_HINT,
  S_PGO_ON,
  S_PGO_OFF,
  S_PGO_ST_OFF,
  S_PGO_ST_NO_SD,
  S_PGO_ST_NO_SECRETS,
  S_PGO_ST_FAILED,
  S_PGO_ST_PAUSED,
  S_PGO_ST_WAITING,
  S_PGO_ST_HANDSHAKE,
  S_PGO_ST_CONNECTED,
  S_PGO_TODAY_FMT,
  S_PGO_PTS_FMT,
  S_PGO_IDLE_FMT,
  S_PGO_BATTERY,
  S_PGO_AUTO_OFF,
  S_PGO_ITEM_FMT,
  S_SAY_PGO_HI,
  S_SAY_PGO_BAG,
  S_SAY_PGO_BOX,
  S_SAY_PGO_BALLS,
  S_SAY_PGO_AWAY_FMT,
  S_BOOK_IN_PGO_FMT,
  STR_COUNT
};

const char *T(StrId id);       // text in the active language (or English if not translated)
const char *medalName(int i);  // medal banner (MED_COUNT)
const char *medalLabel(int i); // short medal label
const char *medalDesc(int i);  // long medal description

void loadLang();             // reads the language from NVS (call in setup)
void setLang(Lang l);        // changes and persists the language
