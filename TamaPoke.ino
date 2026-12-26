// TamaPoke - pixel art tamagotchi inspired by gen 1
// for the Waveshare ESP32-S3-Touch-AMOLED-1.75
//
// Libraries (Library Manager or Waveshare's repo):
//   - "GFX Library for Arduino" (moononournation), with CO5300 QSPI support
//   - "SensorLib" (Lewis He), CST9217 touch driver
//
// Board: ESP32S3 Dev Module | Flash 16MB | PSRAM: OPI PSRAM | USB CDC On Boot: Enabled
//
// The sprites and the species table are generated with tools/sprites.py (emit).

#include <Arduino.h>
#include <Wire.h>
#include "Arduino_GFX_Library.h"
#include "TouchDrvCSTXXX.hpp"
#include <ImuDrv.hpp>  // QMI8658 accelerometer (shakes)
#include <U8g2lib.h>  // U8g2 font format (the Chinese one is the trimmed one in zhfont.h)
#include "zhfont.h"   // trimmed Chinese font (tools/make_zh_font.py)
#include <esp_sleep.h>
#include <nvs.h>  // nvs_get_stats (HEALTH)
#include <driver/gpio.h>
#include "pin_config.h"
#include "species.h"
#include "dex.h"
#include "pet.h"
#include "mega.h"
#include "sport.h"
#include "gym.h"
#include "gyms.h"   // leaders, badges and teams (tools/gen_gyms.py)
#include "fun.h"    // leisure: activities by type
#include "sdmon.h"
#include "rtcbat.h"
#include "i18n.h"
#include "audio.h"
#include "blit.h"
#include "power.h"
#include "farm.h"
#include "regions.h"
#include "chess.h"
#include "wifisync.h"
#include "shake.h"
#include "steps.h"
#include "stackchan.h"
#include "phonesteps.h"
#include "link.h"     // Meet: another board over ESP-NOW
#include "pgp.h"      // Pokemon GO Plus over Bluetooth (pgo_ui.ino)
#include "friendmsg.h" // and the games with a friend (friend_play.ino)
#include "photos.h"
#include "guest.h"
#include "mailbox.h"  // correo con amigos lejos (mail_ui.ino)
#include "voice.h"    // la voz de los amigos en el correo
#include "holiday.h"
#include "memoir.h"
#include "backup.h"
#include "walltime.h"
#include "config.h"
#include <Preferences.h>

// Firmware version. Bump this number on every release (and manifest.json for
// the web installer). Shown on the settings screen and over serial at boot.
// this fork's version: the date it's published (the base is socquique's v1.18)
#define FW_VERSION "2026.12.26"
// web installer build commit: tools/build_web.sh passes it with -DFW_BUILD; empty when building by hand
#ifndef FW_BUILD
#define FW_BUILD ""
#endif

Arduino_DataBus *bus = new Arduino_ESP32QSPI(
  LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
Arduino_CO5300 *panel = new Arduino_CO5300(
  bus, LCD_RESET, 0 /*rotation*/, LCD_WIDTH, LCD_HEIGHT, 6, 0, 0, 0);
// Full framebuffer in PSRAM: we draw everything and flush() (no flicker)
Arduino_Canvas *gfx = new Arduino_Canvas(LCD_WIDTH, LCD_HEIGHT, panel);

TouchDrvCST92xx touch;
// active CJK font: always false for now, loading will come with
// Japanese/Korean/Chinese support (see PR #13)
bool gCjkFont = false;
#define TOUCH_ADDR 0x5A  // CST9217
Pet pet;

// animated sprite from the SD card for the current species (if the file exists)
SdMon mon;          // B/W sprite (fallback and minigame if there's no PMD)
PmdMon pmd;         // multi-action PMD sprite (main screen)
PmdMon evoPmd;      // previous form, only during the evolution flashing
int16_t monFor = -2;
bool monShinyFor = false;
bool monMegaFor = false;

// the pet's behaviour on screen
struct {
  uint8_t mode = 0;     // 0 idle, 1 walk, 2 one-shot gesture
  uint8_t act = PMD_IDLE;
  uint32_t t0 = 0;      // start of the current animation
  uint32_t until = 0;   // end of the current state
  float x = 233, targetX = 233;
  uint8_t activity = 0; // ACT_*: what it's doing on its own
} beh;
// the pet's own life (when it's happy and nobody asks anything of it)
enum : uint8_t { ACT_IDLE = 0, ACT_LOOK, ACT_WALK, ACT_GESTURE, ACT_HOP, ACT_BALL, ACT_DOZE, ACT_SIT, ACT_SEEK, ACT_COUNT };
// expressions above the head (in a round speech bubble)
enum : uint8_t { EMO_NONE = 0, EMO_HEART, EMO_NOTE, EMO_EXCLAIM, EMO_QUESTION, EMO_SWEAT, EMO_DOTS, EMO_ZZZ,
                 EMO_ANGRY, EMO_SPARK, EMO_FOOD };
int8_t forceAct = -1;  // ACT n console: the next activity (testing)
uint8_t emote = EMO_NONE;
uint32_t emoteUntil = 0;
struct { bool on = false; float x = 0, vx = 0; uint32_t last = 0; } ball;  // ball to play alone
// eating and playing: a different way each time (at random)
uint8_t eatStyle = 0, playStyle = 0;
uint32_t eatStart = 0;
uint32_t walkLast = 0;  // instant of the walk's last step (0 = none yet)
#define PET_GROUND 304  // the pet's ground line
PmdMon galleryPmd;  // big sprite in the gallery detail view (PMD/TPK2, legal)

// pokedex gallery
bool galleryOpen = false;
bool galleryDirty = false;
// the pokedex opens on the regions menu; inside a region, pages of 16
int galleryRegion = 0;      // region shown (0-8): one page per region
bool galleryGrid = false;   // inside the region (grid); false = its cover
int galleryPage = 0;        // page inside the region
int16_t galleryDetail = 0;  // dex in detail view, 0 = grid
// DEXALL (serial console, testing): the gallery shows the whole pokedex as
// seen, animated and in colour. RAM only: registers nothing and isn't saved.
bool galleryShowAll = false;

bool screenOff = false;       // short press of the PWR button
uint8_t userDim = 0;          // brightness level chosen in settings (power.h): 0 high, 1 medium, 2 low
bool tempF = false;           // temperature in degrees F (settings; only what's shown)
bool clock12 = false;         // clocks in 12 h with AM/PM (settings, issue #15; 24 h by default)
bool cardOpen = false;        // the pet's card (vertical swipe)
bool kbOpen = false;          // keyboard to rename the pet
char nameBuf[12] = "";
uint8_t nameLen = 0;
uint8_t cardPage = 0;         // 0 profile, 1 battle, 2-3 medals, 4 progress
#define CARD_PAGES 5
bool clockOpen = false;       // pantalla de ajuste de hora (deslizar abajo)
// el RTC perdio la hora al arrancar y aun no hablo con el NTP: la hora sembrada puede ir horas atras. Las
// estancias (plazos entre dos placas) esperan a saberla (guestClock)
bool clockUnsure = false;
// La duda se guarda (NVS "clk", fuera de la copia de seguridad): tras un reinicio, o un apagado con el boton
// (el PMU apaga el ESP32 pero el RTC sigue con la hora sembrada), al arrancar se daba por buena. Se escribe
// solo al cambiar: al sembrar y al llegar la hora de verdad
static void clockUnsureSave(bool v) {
  Preferences p;
  if (p.begin("clk", false)) {
    p.putBool("unsure", v);
    p.end();
  }
}

void clockSure() {
  if (!clockUnsure) return;
  clockUnsure = false;
  clockUnsureSave(false);
}

// bath scene: foam over the pet and cleaning when it pops
uint32_t bathUntil = 0;
bool bathPending = false;
struct { int16_t x, y; uint8_t r, ph; } bubbles[14];
uint32_t feedMenuUntil = 0;   // food picker open until this millis

// the 9 species with their own sprite in flash (fallback without SD): dex -> index
int flashIdxForDex(int16_t dex) {
  static const int8_t IDX[10] = { -1, 3, 4, 5, 0, 1, 2, 6, 7, 8 };
  return (dex >= 1 && dex <= 9) ? IDX[dex] : -1;
}

#define CX 233  // centre of the round screen
#define CY 233
#define PET_CY 202  // vertical centre of the sprite

static const uint16_t INK_K = 0x18C4;  // spriteColor('k')

// icon buttons following the bottom arc of the round screen
// (the outer ones sit higher so they don't leave the circle)
struct Btn {
  int16_t cx, cy;
  const char *const *icon;
};
Btn buttons[4] = {
  { 140, 390, SPR_ICON_FOOD },   // eat
  { 202, 404, SPR_ICON_PLAY },   // play
  { 264, 404, SPR_ICON_LIGHT },  // light
  { 326, 390, SPR_ICON_CLEAN },  // bath
};
#define BTN_HALF 26  // 52x52 button
#define BTN_HIT 36   // touch radius (a bit more generous)
#define FEED_X 134    // food picker: 3 cells of 66 px (berry, candy, medicine)
#define FEED_Y 288    // and above it, if there are any, another row with fish and fruits (from leisure)
#define FEED_H 72
#define FEED_Y2 (FEED_Y - FEED_H - 6)
#define STATUS_Y 22   // top row: streak, temperature, battery and points (centred; lower down more fits)
int16_t gPtsX0 = 258, gPtsX1 = 330;  // where the points ended up (tapping them opens the shop)

// egg cracks ('k' pixels over the sprite)
static const uint8_t CRACK1[][2] = { {15,8},{16,9},{15,10} };
static const uint8_t CRACK2[][2] = { {11,13},{12,14},{11,15},{20,12},{19,13},{20,14} };
// night mode stars
static const uint16_t STARS[][2] = { {120,140},{330,120},{370,210},{95,230},{280,90},{160,95} };

bool wasPressed = false;
// starter choice (first game): Bulbasaur / Charmander / Squirtle, 3 rows
static const int16_t STARTER_DEX[3] = { 1, 4, 7 };
#define STARTER_ROW_Y 110
#define STARTER_ROW_H 70
#define STARTER_ROW_GAP 8
#define STARTER_BK_W 220
#define STARTER_BK_X (CX - STARTER_BK_W / 2)
#define STARTER_BK_Y 350
#define STARTER_BK_H 42
bool starterAskRestore = false;
// boton-CTA de evolucion (centrado, mitad de pantalla)
#define EVO_BTN_W 256
#define EVO_BTN_H 64
#define EVO_BTN_X (CX - EVO_BTN_W / 2)
#define EVO_BTN_Y 172
// the same button on the Growth card (last page): greyed out if it can't evolve yet
#define CEVO_BTN_W 200
#define CEVO_BTN_H 44
#define CEVO_BTN_X (CX - CEVO_BTN_W / 2)
#define CEVO_BTN_Y 304
// farewell CTA button (wider: it carries the name + a phrase)
#define FAR_BTN_W 408
#define FAR_BTN_H 58
#define FAR_BTN_X (CX - FAR_BTN_W / 2)
#define FAR_BTN_Y 176
// the CST9217 signals on the INT pin when there's touch data; we use it to avoid
// reading the I2C bus while the chip is asleep (that read hung for ~1s)
volatile bool gTouchIrq = false;
void IRAM_ATTR touchIsr() { gTouchIrq = true; }
bool gTouchLog = false;  // TOUCHLOG (console): trace of each gesture, for diagnostics
// accelerometer (same I2C bus as touch): shake the egg / make the companion dizzy
SensorQMI8658 imu;
bool imuOk = false;
bool gImuLog = false;  // IMULOG (console): acceleration magnitude, to tune thresholds
ShakeDetector shaker;
StepDetector stepper;
// QMI8658 FIFO: samples are kept even while the CPU sleeps (light sleep:
// it only wakes every 200 ms) and they're all processed when read (console.ino)
#define IMU_SAMPLE_MS 16     // 62.5 Hz
#define IMU_LSB_PER_G 4096.0f  // +-8 g
uint8_t imuAddr = 0;         // QMI8658 I2C address (0x6B or 0x6A)
uint8_t imuFifoCtrl = 0;     // FIFO_CTRL as SensorLib leaves it (stream, 128)
bool imuFifoOk = false;
uint32_t dizzyUntil = 0;  // dizzy (visual only: doesn't change any stat)
#define DIZZY_MS 4000
uint8_t gPhase = PH_DAY;  // PH_DAY / PH_TWILIGHT / PH_NIGHT (from sunrise and sunset)
Weather gWxView;          // this frame's weather
// CLOCKAT console: time (minute of the day) the clocks show, on screen only (-1 = the real one)
int16_t gClockForce = -1;
uint32_t shownClock(uint32_t e) { return gClockForce < 0 ? e : e - e % 86400 + (uint32_t)gClockForce * 60; }
int8_t gWxForce = -1, gPhaseForce = -1;  // WXSET / PHASE console: see a weather or a light without waiting
// holidays: today's (render computes it) and the owner's birthday (NVS "fest", BDAY console)
uint8_t gHoliday = HOL_NONE;
int8_t gHolForce = -1;  // HOLI n console: see a holiday without waiting for its day
int8_t gSeasonForce = -1;  // SEASON n console: see a season
uint8_t gBdayM = 0, gBdayD = 0;
// speech bubble: what the companion says now and then
const char *bubbleText = nullptr;
char bubbleBuf[48];
uint32_t bubbleUntil = 0, nextBubble = 0;
// visit from a farm companion (crosses the landscape, says hello and leaves)
PmdMon visitorPmd;
struct {
  bool on = false;
  int8_t dir = 1;      // +1 to the right
  uint8_t phase = 0;   // 0 arrives, 1 says hello, 2 leaves
  float x = 0, stopX = 0;
  uint32_t t0 = 0, until = 0, last = 0;
  char name[24] = "";
} vis;
uint32_t nextVisit = 0;
// settings, the backup button: choose (save now / restore) and then confirm
enum : uint8_t { BK_NONE = 0, BK_MENU, BK_ASK_RESTORE, BK_ASK_SAVE };
uint8_t backupAsk = BK_NONE;
// its two buttons: wide when choosing, YES / NO when confirming
#define BK_BTN_Y 252
#define BK_BTN_H 52
#define BK_MENU_X0 78
#define BK_MENU_X1 240
#define BK_MENU_W 148
#define BK_YES_X 118
#define BK_NO_X 248
#define BK_YN_W 100
bool statsOpen = false;   // settings: statistics page
// top of the last PMD sprite drawn (hats, accessories, dizziness, speech bubble)
int gPmdTopY = 304 - 150, gPmdTopX = 233;
uint32_t lastRender = 0;
uint32_t sdEpoch = 0;  // +1 each time the SD card is reloaded (the thumbnails change)
// AMOLED protection: dimming on inactivity
uint32_t lastInteract = 0;
uint32_t lastUserAt = 0;     // last real touch (eating by itself and the like don't count): self-care
uint8_t dimStage = 0;        // 0 awake, 1 dimmed (90s), 2 nearly off (5min)
bool swallowGesture = false; // the waking touch doesn't trigger anything
uint32_t holdStart = 0;     // long press on the pet
uint32_t confirmUntil = 0;  // "release?" dialog active until this millis
uint32_t actionUntil = 0;   // long-press dialog: collect (farm) / release
// short notice over any screen ("the egg first", "the SD card is missing")
const char *toastMsg = nullptr;
uint32_t toastUntil = 0;
void toast(const char *m) { toastMsg = m; toastUntil = millis() + 2500; }

// farm (companions stored on the SD card)
bool farmOpen = false;
bool hubOpen = false;    // left of the main screen: farm and sports events
bool chOpen = false;     // tournament and gym events (sports.ino)
bool gymsOpen = false;   // gyms (gyms.ino)
bool funOpen = false;    // leisure: garden, fishing, mine, expedition (fun.ino)
bool linkOpen = false;   // Meet: another board nearby (link_ui.ino)
bool pgoOpen = false;     // Pokemon GO Plus (pgo_ui.ino)
bool friendsOpen = false; // Friends (see Meet and long-distance mail, mail_ui.ino)
PmdMon mailPmd;          // the messenger that brings the mail to the main screen
PmdMon guestPmd;         // the guest staying over
GuestState gst;
static GuestHere guestFake;
static int32_t guestTimeOffset = 0;
static uint64_t guestDeclinedPid = 0;
uint32_t grassFxUntil = 0;  // GRASSFX console: the grass tuft shows for a while (visual only)
// SHOTNAME console: in screenshots, a neutral name instead of the owner's and the friends'
// (visual only, RAM only; empty = the real ones)
char shotName[17] = "";
const char *shownName(const char *real) { return shotName[0] ? shotName : real; }
PmdMon rivalPmd[2];      // tournament: the rivals; gym: the player's (if it isn't the companion) and the leader's
// the events (sport.h): name, what counts, types with an advantage and colour (tournament and gyms)
static const StrId EV_NAME[EV_COUNT] = { S_EV_SPRINT, S_EV_HURDLES, S_EV_SWIM, S_EV_LONGJUMP, S_EV_HIGHJUMP,
                                         S_EV_LIFT, S_EV_CLIMB, S_EV_DIVE, S_EV_SKATE, S_EV_TORCH, S_EV_TRAIL };
static const StrId EV_HOW[EV_COUNT] = { S_HOW_SPRINT, S_HOW_HURDLES, S_HOW_SWIM, S_HOW_LONGJUMP, S_HOW_HIGHJUMP,
                                        S_HOW_LIFT, S_HOW_CLIMB, S_HOW_DIVE, S_HOW_SKATE, S_HOW_TORCH, S_HOW_TRAIL };
static const StrId EV_BONUS[EV_COUNT] = { S_BONUS_SPRINT, S_BONUS_HURDLES, S_BONUS_SWIM, S_BONUS_LONGJUMP,
                                          S_BONUS_HIGHJUMP, S_BONUS_LIFT, S_BONUS_CLIMB, S_BONUS_DIVE,
                                          S_BONUS_SKATE, S_BONUS_TORCH, S_BONUS_TRAIL };
static const uint16_t EV_COL[EV_COUNT] = { 0xC2A8, 0xEB44, 0x2C7B, 0xC4E9, 0x8B9A,
                                           0x7BEF, 0x9407, 0x4C98, 0x4DB8, 0xEA87, 0x5A6E };
bool farmDirty = false;
int farmPage = 0;
int farmDetail = -1;  // index in the farm in detail view, -1 = grid
bool albumOpen = false;  // memory album (inside the farm)
int albumPage = 0;

// shop (page 0: buy) and bag (page 1: use)
bool shopOpen = false;
bool shopDirty = false;
int shopPage = 0;

// summary of the last chess sync: shown once
ChessReport lastReport;
bool reportPending = false;
bool syncRequested = false;  // SYNC console or Wi-Fi just saved: sync now
uint8_t choiceKind = 0;     // decision dialog: 0 none, 1 evolution, 2 farewell
uint32_t choiceUntil = 0;   // closes itself at this millis
int16_t tX0, tY0, tXl, tYl; // gesture in progress (start and last position)
uint32_t tStart = 0;
bool holdFired = false;
bool touchOnGuest = false;  // el gesto empezo sobre el invitado (guest_scene.ino): no es para el compañero
bool touchInScene = false;  // empezo en un juego con el invitado: si el juego acaba con el dedo puesto, no sigue en la principal
bool touchOnMail = false;   // empezo sobre el mensajero o con su carta abierta (mail_ui.ino): no es para el compañero
bool gestureMoved = false;  // el dedo se ha movido en este gesto (ya no es pulsacion larga)
// caricia: pasar el dedo de un lado a otro sobre el bicho
bool strokeFired = false;   // este gesto ya fue caricia (al levantar no es toque ni deslizar)
int16_t strokeLastX = 0, strokeExt = 0;
int8_t strokeDir = 0;
uint8_t strokeTurns = 0;
uint32_t lastStroke = 0;
// the pet's reaction to a gesture: a PMD action (or REACT_SPIN) for a while
#define REACT_SPIN 0xFE    // spin: looks one way and the other very fast
#define REACT_BOUNCE 0xFD  // little hops in place (at its usual size: the PMD Hop
                           // action has a tall canvas and would be drawn smaller)
uint8_t reactAct = 0;
uint32_t reactUntil = 0;
float walkSpeed = 30.0f;  // px/s of the walk (faster if you drag it or tilt it)
// dragging: press still on the pet for a moment and then move the finger
bool dragOn = false, dragFired = false, earlyMove = false;
// circle around the pet: accumulated angle
float circAng = 0, circLast = 0;
bool circHave = false, circFired = false;
// taps on the pet: double tap, tickles
uint32_t lastPetTap = 0, tapTimes[16];
uint8_t tapCount = 0;
uint32_t lastTickle = 0, lastAnnoy = 0;
// orientation: face down turns off and sleeps; tilted, the pet goes downhill
int8_t faceUpSign = -1;   // sign of z with the screen facing up (learnt on touching it)
bool faceDownOff = false; // putting it face down turned the screen off
#define TILT_SIGN 1       // if tilting it goes towards the high side, change to -1
// celebrations: levelling up and the farm harvest
uint32_t levelUpUntil = 0, harvestUntil = 0, hockeyUntil = 0;
uint16_t levelUpShow = 0;
uint32_t unlockUntil = 0;  // region just opened (banner)
uint8_t unlockShow = 0;
char harvestMsg[48];
char hockeyMsg[64];  // hockey practice banner: today's minutes and points
StrId phoneBanner = S_HOCKEY_BANNER;  // its title: hockey or home reward (both come from the phone)
// name of each shop item (ITEM_* order)
static const StrId ITEM_NAME[ITEM_COUNT] = {
  S_ITEM_CANDY, S_ITEM_MEDICINE, S_ITEM_POTION_STR, S_ITEM_POTION_SPD, S_ITEM_SHINY_CHARM,
  S_ITEM_EGG_COMMON, S_ITEM_EGG_RARE, S_ITEM_EGG_LEGEND, S_ITEM_POTION_EVO, S_ITEM_MEGA_STONE,
  S_ITEM_FRUIT_STA, S_ITEM_FRUIT_RES, S_ITEM_FRUIT_VIT, S_ITEM_FRUIT_GOLD, S_ITEM_FISH, S_ITEM_PEARL, S_ITEM_SHARD,
  S_ITEM_EGG_WATER, S_ITEM_EGG_FOSSIL, S_ITEM_POTION_END, S_ITEM_MINT, S_ITEM_SHINY_CANDY,
};

// ---------- shared between tabs (the .ino files are joined in alphabetical order) ----------
// food picker, top row: fish and fruits in the bag
static int feedExtras(uint8_t out[5]) {
  static const uint8_t ITEMS[5] = { ITEM_FISH, ITEM_FRUIT_STA, ITEM_FRUIT_RES, ITEM_FRUIT_VIT, ITEM_FRUIT_GOLD };
  int n = 0;
  for (uint8_t it : ITEMS)
    if (pet.bag[it]) out[n++] = it;
  return n;
}
#define C565(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
#define HORIZON 232  // line where the sky meets the ground
#define C_GOLD C565(0xf0, 0xc0, 0x30)
#define C_RED C565(0xe0, 0x22, 0x22)
bool gNight = false;  // real night (by the clock) or asleep: set by render()
uint8_t gTextSize = 1;
int gFontAscent = 0;  // px from the top edge to the baseline, 0 = classic font
#define CJK_FONT_ZH u8g2_font_tp_zh16
#define CJK_FONT_ZH_S u8g2_font_tp_zh12
int gAsc16 = 0, gAsc12 = 0;  // measured ascent of each Chinese font
uint8_t gReqSize = 1;        // last size requested (textW restores it)
bool screenKeyValid = false;  // (the host renderer invalidates it between scenes)
uint32_t lastScreenKey = 0;

void setup() {
  Serial.setRxBufferSize(8192);  // the transfer to SD arrives in 2 KB blocks
  Serial.begin(115200);
  // CRITICAL: without this, Serial.print BLOCKS the game when there's no
  // serial monitor open on the host (the USB CDC TX buffer fills up
  // and nobody empties it) -> with timeout 0 messages are dropped
  Serial.setTxTimeoutMs(0);
  if (FW_BUILD[0]) Serial.printf("TamaPoke fw v%s (%s)\n", FW_VERSION, FW_BUILD);
  else Serial.printf("TamaPoke fw v%s\n", FW_VERSION);
  loadLang();  // saved language (ES by default)
  Wire.begin(IIC_SDA, IIC_SCL);
  // CST9217 (touch), AXP2101 (PMU) and PCF85063 (RTC) share this I2C bus.
  // Safety net for PMU/RTC (SensorLib does NOT respect this timeout on the
  // touch; the sleeping-touch hang is solved by gating on INT, see
  // handleTouch).
  Wire.setTimeOut(50);

  // CRITICAL: turn on the panel's power (BLDO1=OLED VDD 3.3V) BEFORE
  // initialising the display. If the PMU was reset (total drain), this rail
  // stays OFF and the screen looks black even though the rest of the board works.
  pmuEnablePanel();

  // QSPI at 80MHz (40 by default): the framebuffer flush is the fps
  // bottleneck (~56ms at 40MHz). If the panel shows garbage, drop to 40M.
  if (!gfx->begin(80000000)) Serial.println("gfx->begin() failed");
  {  // brightness level (from the very first frame, no flash) and temperature unit
    Preferences p;
    p.begin("tamapoke", true);
    userDim = p.getUChar("bri", 0) % BRIGHT_LEVELS;
    tempF = p.getBool("tempf", false);
    clock12 = p.getBool("h12", false);
    p.end();
  }
  panel->setBrightness((uint8_t)(180 * userBrightPct(userDim) / 100));
  applyLangFont();  // the saved language's font (classic except CJK)

  touch.setPins(TP_RESET, TP_INT);
  bool touchOk = false;
  for (int i = 0; i < 3 && !touchOk; i++) {  // it sometimes fails on the first try
    touchOk = touch.begin(Wire, 0x5A, IIC_SDA, IIC_SCL);
    if (!touchOk) delay(150);
  }
  if (!touchOk) Serial.println("CST9217 not detected");
  // begin() leaves the chip in command mode (reads the identity and doesn't exit);
  // a hardware reset is needed for it to report touches again
  touch.reset();
  touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
  touch.setMirrorXY(true, true);  // the panel is mounted rotated 180 degrees
  // active-low INT: fires when there's data. Gates the I2C reads (see loop)
  pinMode(TP_INT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TP_INT), touchIsr, FALLING);

  if (imu.begin(Wire, QMI8658_L_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) imuAddr = QMI8658_L_SLAVE_ADDRESS;
  else if (imu.begin(Wire, QMI8658_H_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) imuAddr = QMI8658_H_SLAVE_ADDRESS;
  imuOk = imuAddr != 0;
  if (imuOk) {
    // 62.5 Hz: SensorLib picks the code from the 6DOF table (56 -> 0x7), which with
    // the accelerometer alone is 62.5 Hz (asking for 125 gave 250). Filter at 13 % of
    // ODR (~8 Hz): the default (2.7 %) would swallow footsteps and shakes here.
    imu.configAccel(AccelFullScaleRange::FS_8G, 56.0f, SensorQMI8658::LpfMode::MODE_3);
    imu.enableAccel();
    // steps are counted by steps.h with these samples (the chip's pedometer doesn't
    // count); the FIFO keeps the last 128 (2 s) and is read by hand (console.ino)
    imuFifoOk = imu.configFifo(SensorQMI8658::FifoMode::STREAM, SensorQMI8658::FifoSamples::SAMPLES_128) &&
                imuReg(0x14, &imuFifoCtrl, 1);
    imuFifoCtrl &= 0x7F;  // without FIFO_rd_mode
    if (!imuFifoOk) Serial.println("QMI8658 FIFO not available");
  } else {
    Serial.println("QMI8658 not detected");
  }

  pet.begin();
  {  // NVS at boot (see printMemHealth): if it's nearly full, make it show in the log
    nvs_stats_t nv = {};
    if (nvs_get_stats(nullptr, &nv) == ESP_OK)
      Serial.printf("nvs: %u of %u entries used%s\n", (unsigned)nv.used_entries, (unsigned)nv.total_entries,
                    nv.free_entries < nv.total_entries / 8 ? " (NEARLY FULL: saves may fail)" : "");
  }
  sdBegin();
  thumbs.load();
  farmLoad(pet);  // farm species: they don't come from eggs or evolution

  // real clock: applies the time it was off
  rtcBegin();
  batBegin();
  pwrSetup();
  uint32_t e = rtcEpoch();
  if (e == 0) {
    // Without a backup battery, the PCF85063 loses the time when power is
    // cut. Always seeding the fixed date would move game time BACKWARDS
    // relative to what's already saved, and that breaks the streak, the age and the time
    // of the scene. It's seeded with the last time seen, if later, so
    // time never goes backwards. The minutes spent off are lost
    // all the same (without an RTC there's no way to know them), but nothing gets out of step.
    uint32_t seed = 1767225600UL;             // truly blank RTC
    uint32_t seen = pet.savedEpoch();         // uses the NVS pet already has open
    if (seen > seed) seed = seen;
    rtcSetEpoch(seed);
    e = rtcEpoch();
    clockUnsure = true;
    clockUnsureSave(true);
    Serial.printf("RTC has no time: seeded at %u%s\n", seed,
                  seen > 1767225600UL ? " (from the last saved time)" : "");
  }
  if (!clockUnsure) {  // sembrada en un arranque anterior y aun sin NTP: sigue sin saberse
    Preferences p;
    if (p.begin("clk", false)) {
      clockUnsure = p.getBool("unsure", false);
      p.end();
    }
    if (clockUnsure) Serial.println("RTC: hora aun sin confirmar (sembrada antes, sin NTP desde entonces)");
  }
  pet.syncClock(e);
  powerBootLog(e);  // why it booted (power-loss diagnostics: POWER console)
  // boots with the screen on: if it was asleep because the screen was off, it wakes up
  // (at night it stays asleep until morning)
  pet.screenNap(false);

  audioBegin();  // ES8311 + I2S + amplifier (plays a boot jingle)

  {
    Preferences f;
    f.begin("fest", true);
    gBdayM = f.getUChar("bm", 0);
    gBdayD = f.getUChar("bd", 0);
    f.end();
  }

  // el correo antes que la tarea de red: ella usa su cerrojo y su cola (mailNetSync)
  mailBegin();  // correo con amigos lejos (lo que salia o llego se conserva)
  guestBegin();
  netSetUsb(usbPresent());
  netBegin();  // weather every hour and, with USB, Stack-chan (on the other core)
  linkSetGameHandler(friendRx);  // Meet: the messages of the games with a friend
  pgpBegin();  // Pokemon GO Plus: if it was left on, it advertises again (reads /secrets.csv)

  lastInteract = lastUserAt = millis();
}

// loads/unloads the SD sprite when the species changes
void ensureMon() {
  if (pet.speciesId == monFor && monShinyFor == pet.shiny && monMegaFor == pet.isMega() && !sdDirty) return;
  // the files just received may include a new thumbs.bin, which used to be
  // loaded only in setup(): without this it didn't show in the gallery until a reboot
  if (sdDirty) { thumbs.unload(); thumbs.load(); sdEpoch++; }
  sdDirty = false;
  monFor = pet.speciesId;
  monShinyFor = pet.shiny;
  monMegaFor = pet.isMega();
  mon.unload();
  pmd.unload();
  beh.x = beh.targetX = 233;
  beh.mode = 0;
  beh.until = 0;
  if (pet.speciesId >= 1 && pet.speciesId <= DEX_COUNT) {
    if (monMegaFor) pmd.load(pet.speciesId, pet.shiny, true);  // mega evolved (mega.h)
    if (!pmd.loaded) pmd.load(pet.speciesId, pet.shiny);       // main: PMD
    if (!pmd.loaded) mon.load(pet.speciesId, pet.shiny);  // fallback: B/W
  }
}

// the rest of HEALTH (the heartbeat and the console), to see on the board what is running tight: the least
// the loop's stack has had free (8 KB; the chess sync does TLS here) and
// the network task's, free PSRAM (sprites, background, downloads) and the NVS entries used:
// with this partition table it's 20 KB, and if it fills up saves fail silently
void printMemHealth() {
  nvs_stats_t nv = {};
  nvs_get_stats(nullptr, &nv);
  Serial.printf(" stk=%u net=%u psram=%u psmin=%u nvs=%u/%u\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr),
                (unsigned)netStackFree(), (unsigned)ESP.getFreePsram(), (unsigned)ESP.getMinFreePsram(),
                (unsigned)nv.used_entries, (unsigned)nv.total_entries);
}

void loop() {
  uint32_t now = millis();
  pet.update(now);
  {  // acaba la despedida (o soltarlo): los huevos salen bajo el dedo y un toque ya elegia uno
    static bool habiaCer = false;
    bool cer = pet.ceremony != CER_NONE;
    if (habiaCer && !cer) tapGuard(800);
    habiaCer = cer;
  }

  // the amplifier follows the sleep state (the call returns immediately if it doesn't change).
  // Here it covers every path: the light button, night-time sleep and the one that arrives
  // applied from offline progression.
  audioSetSleeping(pet.sleeping);

  // signals with a sound when the pet becomes ready to evolve
  // (including meeting it on waking). canEvolveNow is false while asleep.
  static bool wasEvoReady = false;
  bool evoReady = pet.wantEvolveButton() && !guestCompanionAbroad();  // de visita no hay boton (suena al volver)
  if (evoReady && !wasEvoReady) sfxPlay(SFX_MEDAL);
  wasEvoReady = evoReady;
  // a gloomy warning when the pet is about to run away from neglect
  static bool wasRunReady = false;
  bool runReady = pet.canRunawayNow() && !guestCompanionAbroad();
  if (runReady && !wasRunReady) sfxPlay(SFX_DENY);
  wasRunReady = runReady;

  handleTouch();
  handleShake(now);
  handleSerial();
  ensureMon();

  // short press of PWR: screen on/off
  static uint32_t lastPwr = 0;
  if (now - lastPwr > 250) {
    lastPwr = now;
    if (pwrShortPressed()) {
      screenOff = !screenOff;
      pet.screenNap(screenOff);  // screen off = time to sleep; on = awake
      if (!screenOff) wakeUI();
    }
  }
  // on battery and 5 min untouched it turns itself off, like with the button (autoScreenOff, power.h)
  static uint32_t noUsbSince = 0;
  PowerCtx pw = powerCtx(now);
  if (pw.usb) noUsbSince = 0;
  else if (!noUsbSince) noUsbSince = now ? now : 1;
  if (autoScreenOff(pw, noUsbSince ? now - noUsbSince : 0)) {
    screenOff = true;
    pet.screenNap(true);
  }

  updateBrightness(now);

  // battery at the safe limit (no USB): the save is written and the PMU powers off before the
  // cell drops further; the RTC keeps the time
  if (batShouldShutdown() && !usbPresent()) {
    pet.flushSave();
    panel->setBrightness(0);
    batPowerOff();
  }

  // writes the periodic autosave ONLY with the screen dimmed/off or
  // asleep: writing to NVS freezes both cores for ~1s (flash cache off),
  // and here there's no animation to cut or finger waiting for a response. With 90s
  // of inactivity the screen already dims, so it's written right away; active
  // use persists anyway through each action's saves (eat/play/...).
  if (pet.savePending() && (screenOff || dimStage >= 1 || pet.sleeping)) {
    pet.flushSave();
  }

  // network: with USB it stays online for Stack-chan; its commands are run here
  static uint32_t lastUsb = 0;
  if (now - lastUsb > 2000) {
    lastUsb = now;
    bool usb = usbPresent();
    netSetUsb(usb);
    // plugged in and nobody attending to it for 10 min: it looks after itself (up to half)
    pet.setGuardian(usb && idleSince(now, lastUserAt) > 10UL * 60 * 1000);
  }
  stackchanService();
  // Meet: the radio talks to another board (link.cpp). If it closed by itself (3 min untouched), the page does too
  if (linkActive()) {
    linkSetSelf(pet.isEgg() || pet.vacant ? 0 : pet.speciesId, pet.shiny, pet.level());
    linkLoop(now);
    // on the page, whatever arrives from the other board (someone arriving or leaving, a question) turns on the
    // screen: otherwise, with USB the standby clock would cover the question (doesn't count as a touch)
    static uint8_t vistos = 0, vistoSt = LP_IDLE;
    uint8_t n = linkNearbyCount(), st = linkPairing().st;
    if (linkOpen && (n != vistos || st != vistoSt)) wakeScreen(now);
    vistos = n;
    vistoSt = st;
    // la pregunta de amistad sale sola (o al volver de la pagina de un amigo) bajo el dedo: el toque
    // que iba a una fila la contestaba, casi siempre que no
    static bool promptVisto = false;
    // tapada aun no se ve: lo que render() dibuja antes que la pagina (una carrera a la que se fue desde la
    // lista, la tienda...), la pagina de un amigo o una pregunta suya encima
    bool tapada = shopOpen || farmOpen || chOpen || gymsOpen || funOpen || wifiPortalActive() || friendScreenOpen() ||
                  friendOverlay();
    bool prompt = linkOpen && !tapada && st == LP_PROMPT;
    if (prompt && !promptVisto) tapGuard(600);
    promptVisto = prompt;
  }
  friendLoop(now);  // games with a friend: deadlines, the pokedex and the photo of the day
  // mail with faraway friends: the time for the network task; after closing Meet the friends may have
  // changed (or their mailbox); a gift that didn't arrive in 14 days comes back; the main screen's messenger
  mailTick(pet.lastSeenEpoch);
  static bool linkEra = false;
  if (linkEra && !linkActive()) mailRefreshFriends();
  linkEra = linkActive();
  uint8_t devuelto;
  if (mailTakeRefund(devuelto)) {
    if (!friendTestMode() && devuelto < ITEM_COUNT) {
      pet.give(devuelto, 1);
      pet.flushSave();  // ya salio de la cola en la NVS: que no se pierda con un reinicio
      if (pet.vacant) tapGuard(600);  // un huevo que vuelve mete una fila en el selector, bajo el dedo
    }
    toast(T(S_ML_BACK));
  }
  guestTick(now);
  mailVisitTick(now);
  if (linkOpen && !linkActive()) linkOpen = false;

  // NTP time (at boot and every hour): if the clock has drifted more than 10 s
  // (or stopped without power), it's corrected. Without applying progression: if it was
  // stopped, that time doesn't count for the pet.
  uint32_t utcNtp;
  if (netTimeTake(utcNtp) && utcNtp > 1700000000) {
    clockSure();  // ya se sabe la hora (corregida abajo si hacia falta)
    uint32_t wall = wallFromUtc(utcNtp), rtc = rtcEpoch();
    int32_t diff = (int32_t)(wall - rtc);
    if (diff >= 10 || diff <= -10) {
      rtcSetEpoch(wall);
      pet.setClock(wall);
      Serial.printf("time: corrected %+ld s\n", (long)diff);
    }
  }
  uint8_t lugar = netPlaceNews();  // the Wi-Fi portal's new city (the clock is corrected with the NTP that follows)
  if (lugar) toast(T(lugar == 1 ? S_PLACE_OK : S_PLACE_BAD));

  // Wi-Fi setup portal: on saving, close and sync
  if (wifiPortalActive() && wifiPortalLoop()) {
    delay(1500);  // let the phone receive the "saved" page
    if (wifiPortalReset()) ESP.restart();  // new game: without saving anything, the pet in RAM is the old one
    wifiPortalStop();
    pet.setEasyRegions(wifiPortalEasy());
    toast(T(S_WIFI_SAVED));
    syncRequested = true;
  }

  // daily chess sync: the first time a new day is seen
  // (at midnight if it's on; if it was off, when turned on). If
  // it fails, it retries after 30 min. Without a chess.com account it isn't attempted.
  static uint32_t nextSyncCheck = 0;
  if (!wifiPortalActive() && !linkActive() && (syncRequested || (int32_t)(now - nextSyncCheck) >= 0)) {
    nextSyncCheck = now + 60000;
    if (syncRequested || (wifiHasCreds() && rtcEpoch() / 86400 != chessSyncDay())) {
      bool manual = syncRequested;
      syncRequested = false;
      if (chessHasAccount() && !runChessSync(manual)) nextSyncCheck = now + 30UL * 60 * 1000;
    }
  }

  // records the real time every 30 s (persisted in every game save)
  static uint32_t lastClock = 0;
  if (now - lastClock > 30000) {
    lastClock = now;
    uint32_t e = rtcEpoch();
    if (e) pet.lastSeenEpoch = e;
    pet.setWeather(petWeather());
    // at night, if nobody turns off its light, it goes to sleep by itself (and gets up in the morning)
    if (pet.lastSeenEpoch)
      pet.nightCheck((int)((pet.lastSeenEpoch / 60) % 1440), idleSince(now, lastInteract) > 10UL * 60 * 1000);
  }

  // daily backup to the SD card (just one: the new one replaces yesterday's),
  // with the screen dark or the pet asleep (writes whatever is pending first)
  static uint32_t backupDay = 0, nextBackupTry = 0;
  if (sdReady && pet.lastSeenEpoch && (screenOff || dimStage >= 1 || pet.sleeping) &&
      (int32_t)(now - nextBackupTry) >= 0) {
    nextBackupTry = now + 60000;
    uint32_t d = pet.lastSeenEpoch / 86400, e;
    if (!backupDay) backupDay = backupInfo(e) ? e / 86400 : 1;  // 1: there's none yet
    // a freshly started save (NVS erased, or a new board before RESTORE) doesn't overwrite the only
    // backup: still choosing a starter, or with only the starter in the Pokedex. The manual backup (SAVE NOW) does
    if (d != backupDay && !pet.awaitingStarter() && pet.registeredCount() >= 2) {
      pet.flushSave();
      if (backupSave(pet.lastSeenEpoch)) backupDay = d;
      else nextBackupTry = now + 3600000UL;
    }
  }

  visitTick(now);
  bubbleTick(now);

  // eating: a different way each time (and sometimes it says so)
  static bool comia = false;
  if (pet.eating() && !comia) {
    eatStart = now;
    eatStyle = random(4);
    if (eatStyle == 1) showEmote(EMO_HEART, EAT_ANIM_MS);
    if (eatStyle == 2) showEmote(EMO_NOTE, EAT_ANIM_MS);
    if (eatStyle == 3 || !random(3)) {
      bubbleText = T(S_SAY_YUM);
      bubbleUntil = now + EAT_ANIM_MS;
    }
  }
  comia = pet.eating();
  // playing: little hops, a spin, the ball, a pose or a jump with "what fun"
  static uint16_t jugadas = 0xFFFF;
  if (jugadas == 0xFFFF) jugadas = pet.playSeq;
  if (pet.playSeq != jugadas) {
    jugadas = pet.playSeq;
    playStyle = random(5);
    if (playStyle == 0) { react(REACT_BOUNCE, 1800, nullptr); showEmote(EMO_NOTE, 1800); }
    else if (playStyle == 1) { react(REACT_SPIN, 1500, nullptr); showEmote(EMO_SPARK, 1500); }
    else if (playStyle == 2 && pmd.has(PMD_WALKL)) {  // to the ball for a while
      behEnd(now);
      beh.activity = ACT_BALL;
      beh.mode = 0;
      ball.on = true;
      ball.x = beh.x + 40;
      ball.vx = 160;
      ball.last = now;
      beh.until = now + 6000;
      showEmote(EMO_EXCLAIM, 1000);
    } else if (playStyle == 3) { react(pmd.has(PMD_POSE) ? PMD_POSE : REACT_BOUNCE, 1600, nullptr); showEmote(EMO_HEART, 1600); }
    else react(REACT_BOUNCE, 1500, T(S_SAY_FUN));
  }
  // took a medicine by itself
  if (pet.takeSelfMed()) {
    bubbleText = T(S_SAY_SELFMED);
    bubbleUntil = now + 4000;
    sfxPlay(SFX_EAT);
  }
  // mega evolved (stone) or went back to its form (the day passed)
  bool megaOn;
  if (pet.takeMegaChange(megaOn)) {
    bubbleText = T(megaOn ? S_SAY_MEGA : S_SAY_MEGA_END);
    bubbleUntil = now + 4000;
    showEmote(megaOn ? EMO_EXCLAIM : EMO_DOTS, 2000);
  }
  // today's steps sent by the phone (iPhone Shortcut): those beyond the board's count
  uint32_t movil;
  uint16_t hk;
  if (phoneHockeyTake(hk)) {  // hockey minutes (phone Shortcut)
    uint8_t pts = pet.hockey(hk);
    if (!pts && pet.hockeyPts >= HOCKEY_PTS_MAX)  // it already had today's
      snprintf(hockeyMsg, sizeof(hockeyMsg), T(S_HOCKEY_MAX_FMT), pet.hockeyMin);
    else
      snprintf(hockeyMsg, sizeof(hockeyMsg), T(S_HOCKEY_FMT), pet.hockeyMin, pts);
    phoneBanner = S_HOCKEY_BANNER;
    hockeyUntil = now + 8000;
    if (pts) {
      sfxPlay(SFX_MEDAL);
      pet.flushSave();  // now: with the screen on it wouldn't be saved for 90 s (a power cut lost them)
    }
    Serial.printf("hockey: +%u min, today %u min, +%u points\n", hk, pet.hockeyMin, pts);
  }
  uint8_t premioCasa;
  if (phoneRewardTake(premioCasa)) {  // home reward (a parent's phone Shortcut)
    uint8_t pts = pet.reward(premioCasa);
    snprintf(hockeyMsg, sizeof(hockeyMsg), T(S_REWARD_FMT), pts, pet.rewardPts);
    phoneBanner = S_REWARD_BANNER;
    hockeyUntil = now + 8000;
    wakeScreen(now);  // let it be seen: with USB the screen is usually on the standby clock
    if (pts) {
      sfxPlay(SFX_MEDAL);
      pet.flushSave();  // the phone already said "ok": don't lose it to a power cut in the next 90 s
    }
    Serial.printf("home reward: asks %u, gives %u, today %u\n", premioCasa, pts, pet.rewardPts);
  }
  if (phoneStepsTake(movil)) {
    pet.phoneSteps(movil);
    Serial.printf("phone steps: %lu, today %lu\n", (unsigned long)movil, (unsigned long)pet.stepsToday);
  }
  // Pokemon GO Plus: catches and stops made by the emulator (pgo_ui.ino)
  pgpLoop(now);
  pgoTick(now);
  // ten thousand steps today: reward (seen when the screen is turned on if it was off)
  if (!screenOff && pet.takeStepBonus()) {
    bubbleText = T(S_SAY_STEP_BONUS);
    bubbleUntil = now + 5000;
    sfxPlay(SFX_MEDAL);
    showEmote(EMO_HEART, 2000);
  }

  // new region opened (all the egg species of the previous one were registered)
  static uint32_t lastUnlockCheck = 0;
  static uint8_t knownUnlocked = 0;
  if (now - lastUnlockCheck > 5000) {
    lastUnlockCheck = now;
    uint8_t u = pet.unlockedRegions();
    if (knownUnlocked && u > knownUnlocked) {
      unlockShow = u - 1;
      unlockUntil = now + 6000;
      sfxPlay(SFX_MEDAL);
    }
    knownUnlocked = u;
  }

  // levelled up (same individual): celebrate it. Changing species (hatching,
  // evolving, taking one off the farm) only restarts the count.
  static int16_t lvSpecies = -2;
  static uint16_t lvLast = 0;
  if (pet.speciesId != lvSpecies || pet.isEgg()) {
    lvSpecies = pet.speciesId;
    lvLast = pet.level();
  } else if (pet.level() > lvLast) {
    lvLast = pet.level();
    levelUpShow = lvLast;
    levelUpUntil = now + 3000;
  }

  // farm harvest: in the morning, the first time the screen is looked at
  static uint32_t lastHarvestTry = 0;
  if (now - lastHarvestTry > 20000 && dimStage == 0 && mainScreenFree() && !pet.isEgg()) {
    lastHarvestTry = now;
    uint8_t hp, hi;
    if (pet.farmHarvest(farmReady() ? farmCount() : 0, hp, hi)) {
      char p1[16];
      snprintf(p1, sizeof(p1), T(S_HARVEST_PTS_FMT), hp);
      snprintf(harvestMsg, sizeof(harvestMsg), "%s%s%s", hp ? p1 : "", hp && hi != 0xFF ? "  " : "",
               hi != 0xFF ? T(ITEM_NAME[hi]) : "");
      harvestUntil = now + 6000;
      sfxPlay(SFX_MEDAL);
    }
  }

  // steps (steps.h, with the FIFO samples) every 5 s; also moves the count to a new day
  static uint32_t lastStepRead = 0;
  if (imuOk && now - lastStepRead > 5000) {
    lastStepRead = now;
    pet.addSteps(stepper.take());
  }

  // album: each ending is recorded on the SD card
  MemRec mem;
  if (pet.takeMemoir(mem)) memoirAdd(mem);

  // health heartbeat every 5 min (for the soak test; dropped if there's no monitor)
  static uint32_t lastHealth = 0;
  if (now - lastHealth > 300000) {
    lastHealth = now;
    Serial.printf("HEALTH up=%lus heap=%u min=%u bat=%d%% mv=%d chg=%d usb=%d dim=%u off=%d",
                  (unsigned long)(now / 1000), ESP.getFreeHeap(), ESP.getMinFreeHeap(),
                  batPercent(), batMillivolts(), batCharging() ? 1 : 0,
                  usbPresent() ? 1 : 0, dimStage, screenOff ? 1 : 0);
    printMemHealth();
  }

  // Draw rate (power.h): 10 fps with the pet in use, less the longer it goes untouched,
  // 85 ms in a game/bag (a safe margin so the redraw doesn't step on the previous frame's DMA
  // send: at 40-65 ms it overlapped and caused black flashes).
  // With the screen off nothing is drawn: at brightness 0 nothing is visible, but the redraw and the
  // DMA flush of the canvas framebuffer kept running at 10 fps, and measured that's 70 ms of
  // work in every 100 (46 of them just the push). Each render repaints the whole
  // scene, so nothing is left half-done; and with lastRender frozen, the first
  // frame after waking comes out immediately.
  PowerCtx pc = powerCtx(millis());
  netSetAwake(netStayOnline(pc));  // on battery, the network while it's awake (the phone, Stack-chan)
  audioSetIdle(!amplifierWanted(pc));  // the amplifier draws power when idle
  batSetPollMs(powerCacheMs(pc));
  uint32_t interval = frameIntervalMs(pc);
  bool drewFrame = false;
  if (interval && now - lastRender >= interval) {
    lastRender = now;
    drewFrame = render();
  }
  // yields the CPU on passes that don't draw: without this the loop spins at full speed
  // between frames; 1 ms isn't noticeable on touch (read every 20 ms) and the frame isn't delayed
  if (!drewFrame) idleWait(pc);
}

// current power state (see power.h)
PowerCtx powerCtx(uint32_t now) {
  PowerCtx c;
  c.idleMs = idleSince(now, lastInteract);
  c.screenOff = screenOff;
  c.sleeping = pet.sleeping;
  c.usb = usbPresent();
  c.charging = batCharging();
  c.batPct = batPercent();
  c.userDim = userDim;
  c.radioHold = pgpActive();  // the Pokemon GO Plus Bluetooth can't survive a light sleep
  return c;
}

// the user has interacted: the normal draw rate comes back (without waiting for the next
// frame of a slow rate) and the amplifier turns on before anything plays
void wakeUI() {
  uint32_t now = millis();
  lastUserAt = now;
  wakeScreen(now);
}

// just the screen (also used by visible events, which aren't a touch)
void wakeScreen(uint32_t now) {
  uint32_t iv = frameIntervalMs(powerCtx(now));
  bool slow = !iv || iv > 100;  // screen off or slow rate: draw now, without waiting for the frame
  lastInteract = now;
  // the forced frame respects the 85 ms between redraws (otherwise it overlaps the previous one's DMA)
  if (slow) lastRender = (now - lastRender >= 85) ? 0 : lastRender - 15;
  audioSetIdle(false);
}

// brightness by sleep + inactivity (AMOLED protection) and battery
void updateBrightness(uint32_t now) {
  // visible events wake the screen by themselves
  if (!screenOff && (pet.evolving() || pet.ceremony || pet.eating() || pet.showHeart())) {
    if (dimStageFor(idleSince(now, lastInteract)) != DIM_AWAKE) wakeScreen(now);  // eating by itself isn't a touch
    else lastInteract = now;
  }
  PowerCtx c = powerCtx(now);
  dimStage = dimStageFor(c.idleMs);
  uint8_t target = brightnessFor(c);
  static uint8_t current = 255;
  if (target != current) {
    current = target;
    panel->setBrightness(target);
  }
}

// Pause of a loop pass that didn't draw. With the screen off, or on but nearly
// off (5 min untouched), and without USB the CPU sleeps (light sleep) until the next frame or
// 200 ms: it wakes on the timer or a touch (the touch INT goes low). Not with USB, so as
// not to lose the SD card's serial port: checked uncached, in case it was just plugged in.
void idleWait(PowerCtx c) {
  // doesn't sleep right after drawing (the frame's DMA push is still running) nor with an alert playing
  // nor with Meet open: the radio has to hear the other board
  // nor with the radio still on: the network task turns it off as soon as the board can sleep, and a
  // light sleep in the middle would cut the connection (also the every-3 h sync on battery)
  // nor with the Pokemon GO Plus on (cpuSleepAllowed): it would cut the connection to the phone
  if (cpuSleepAllowed(c) && !linkActive() && millis() - lastRender >= 100 && !audioBusy() && !netRadioOn()) {
    c.usb = usbPresentNow();
    if (!cpuSleepAllowed(c)) { delay(idleDelayMs(c)); return; }
    // off with PWR the touch doesn't count: it neither prevents sleeping (a finger resting in the pocket) nor wakes it
    bool tactil = touchWakes(c);
    if (tactil && digitalRead(TP_INT) == LOW) { gTouchIrq = true; delay(1); return; }  // touch pending: no sleep
    if (!netSleepTake()) { delay(idleDelayMs(c)); return; }  // the Wi-Fi radio is in use: no sleep
    uint32_t ms = POWER_SLEEP_MS;
    uint32_t iv = frameIntervalMs(c);
    if (iv) {  // screen on: until the next frame
      uint32_t due = lastRender + iv - millis();
      if ((int32_t)due < (int32_t)ms) ms = (int32_t)due > 1 ? due : 1;
    }
    esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
    if (tactil) {
      gpio_wakeup_enable((gpio_num_t)TP_INT, GPIO_INTR_LOW_LEVEL);
      esp_sleep_enable_gpio_wakeup();
    }
    esp_light_sleep_start();
    netSleepGive();
    // the touch interrupt goes back to edge-triggered (as attachInterrupt left it); a touch
    // that already pulled the line low is registered by hand
    if (tactil) {
      gpio_wakeup_disable((gpio_num_t)TP_INT);
      gpio_set_intr_type((gpio_num_t)TP_INT, GPIO_INTR_NEGEDGE);
      if (digitalRead(TP_INT) == LOW) gTouchIrq = true;
    }
    return;
  }
  delay(idleDelayMs(c));
}
