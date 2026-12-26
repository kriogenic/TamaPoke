#include "wifisync.h"
#include "rtcbat.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WebSocketsClient.h>
#include <Preferences.h>
#include <time.h>
#include <esp_sntp.h>
#include "walltime.h"
#include "config.h"
#include "i18n.h"  // gLang: the portal page comes out in the board's language
#include "wifipick.h"
#include "phonesteps.h"  // phone steps (server on the home network)
#include "mailbox.h"     // mail with faraway friends
#include "backup.h"      // the date of the backup, on the reset page
#include "sdmon.h"       // sdReady
#include "pgp.h"         // Pokemon GO Plus: catch, spin, LED and device are set here
#include <mbedtls/platform.h>
#include <esp_heap_caps.h>

static WebServer *server = nullptr;
static DNSServer *dns = nullptr;
static bool guardado = false;
static uint32_t portalHasta = 0;
static volatile bool portalOn = false;
static volatile bool linkOn = false;  // the Meet page has the radio (link.cpp)
#define PORTAL_MS (5UL * 60 * 1000)  // the access point closes itself after 5 min

// the radio belongs to one at a time: the network task, the chess sync and the
// portal take turns with this lock
static SemaphoreHandle_t netMx = nullptr;
static void netLock() { if (netMx) xSemaphoreTake(netMx, portMAX_DELAY); }
static void netUnlock() { if (netMx) xSemaphoreGive(netMx); }

static String credGet(const char *key) {
  Preferences p;
  p.begin("wifi", true);
  String s = p.getString(key, "");
  p.end();
  return s;
}

// up to three networks; the first with the usual keys ("ssid"/"pass"). The
// form fields are named the same as the keys.
static const char *const KEY_SSID[WIFI_SLOTS] = { "ssid", "ssid2", "ssid3" };
static const char *const KEY_PASS[WIFI_SLOTS] = { "pass", "pass2", "pass3" };

bool wifiHasCreds() {
  for (uint8_t i = 0; i < WIFI_SLOTS; i++)
    if (credGet(KEY_SSID[i]).length()) return true;
  return false;
}
bool mcpConfigured() { return credGet("mcp").length() > 0; }

// the location (NVS "place"): q = the city as typed in the portal, until it's looked up; name,
// lat, lon and tz (IANA) = what was found; auto = how: 0 typed, 1 from the connection, 2 the city
// of the phone's zone; ptz = the phone's zone; off = the offset from the last time the
// weather arrived. With nothing, config.h's (WX_*, TZ_STD_OFFSET_H...)
static String lugarGet(const char *key) {
  Preferences p;
  p.begin("place", true);
  String s = p.getString(key, "");
  p.end();
  return s;
}

static String htmlEsc(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

// ---------- setup page ----------

// The page comes out in the board's language (the one being read when the
// portal opens). It isn't in i18n.cpp: the phone's browser draws it, and the
// Chinese text in i18n.cpp ends up in the firmware font. It also sends the phone's
// time zone (ptz, from its settings: no network needed), for the clock
// of boards without a location of their own (buscarPorRed).
static const char PAGINA_EN[] PROGMEM = R"(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>TamaPoke</title>
<style>body{font-family:sans-serif;max-width:420px;margin:24px auto;padding:0 16px}
input{width:100%;padding:10px;margin:6px 0 14px;font-size:16px;box-sizing:border-box}
input[type=checkbox]{width:auto;margin:0 8px 0 0}
select{width:100%;padding:10px;margin:6px 0 14px;font-size:16px}
button{width:100%;padding:12px;font-size:17px}small{color:#666}.r{color:#fff;background:#c22;border:0}</style></head><body>
<h2>TamaPoke Wi-Fi</h2><p>Your Wi-Fi: the board uses it to sync chess.com points every night and to
get the weather.</p>
<form method="post" action="/save"><datalist id="redes">{L}</datalist><p><b>Wi-Fi 1</b>{1}</p>
<label>Name</label><input name="ssid" list="redes" autocapitalize="none" autocorrect="off"><label>Password</label><input name="pass" type="password">
<p><b>Wi-Fi 2</b> (optional){2}</p>
<label>Name</label><input name="ssid2" list="redes" autocapitalize="none" autocorrect="off"><label>Password</label><input name="pass2" type="password">
<p><b>Wi-Fi 3</b> (optional){3}</p>
<label>Name</label><input name="ssid3" list="redes" autocapitalize="none" autocorrect="off"><label>Password</label><input name="pass3" type="password">
<small>Tap a name box to pick one of the networks the board found nearby (or type it, for a hidden
one). Up to three networks, e.g. home, school and a phone hotspot: the board joins the
strongest one it can see. 2.4 GHz only: on an iPhone hotspot, turn on Maximize
Compatibility. Public Wi-Fi with a sign-in page (airports, hotels) won't work: the board can't
accept it. Use a phone hotspot there.</small><br><br>
<label>City (optional)</label>
<input name="city" maxlength="60" placeholder="e.g. Lyon, France">
<small>Sets the clock's time zone and where the weather comes from. If several places share the
name, add the state or country after a comma (Springfield, IL). Now: {P}</small><br><br>
<label>chess.com username (optional)</label>
<input name="chess" maxlength="25" autocapitalize="none" autocorrect="off" spellcheck="false">
<small>Turns your chess.com games into points. The first sync (and the first one after a new
username) only records your current results; earlier games don't pay.</small><br><br>
<label><input type="checkbox" name="easy" value="1"{E}>Easy regions</label><br>
<small>For a faster game: the next region opens once 10 Pokémon of a region are registered,
instead of every common and rare one. If you turn it off later, regions already open stay
open.</small><br><br>
<p><b>Pokémon GO Plus</b></p>{D}
<label><input type="checkbox" name="pgc" value="1"{C}>Catch Pokémon</label><br>
<label><input type="checkbox" name="pgs" value="1"{S}>Spin PokéStops</label><br>
<label><input type="checkbox" name="pgl" value="1"{LED}>LED on IO18</label><br>
<small>What the GO Plus does on its own while it's on (switch it on from the GO PLUS page). The
device list comes from secrets.csv on the SD card. LED: only if you connected one to the rear header; it's lit
while the GO Plus is on, and the GO PLUS page gets a brightness slider.</small><br><br><input type="hidden" name="pg" value="1">
<label>Stack-chan voice control (optional)</label>
<input name="mcp" placeholder="wss://api.xiaozhi.me/mcp/?token=...">
<small>Only if you have a Stack-chan or another xiaozhi voice assistant: paste the MCP endpoint
from its app. Otherwise leave this empty.</small><br><br>
<small>Leave a field empty to keep what was saved before. To remove a Wi-Fi network (in its name),
the city, the chess.com username or the voice control endpoint, enter a single -</small><br><br>
<button>Save</button><input type="hidden" name="ptz" id="ptz"></form>
<hr style="margin:28px 0"><p><b>Start over</b></p>
<small>Erase the current game, farm, album and friends, and pick a starter again. It asks before erasing.</small><br><br>
<form method="post" action="/reset"><button class="r">Reset TamaPoke...</button></form>
<script>try{document.getElementById("ptz").value=Intl.DateTimeFormat().resolvedOptions().timeZone||""}catch(e){}</script>
</body></html>)";

static const char PAGINA_ZH[] PROGMEM = R"(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>TamaPoke</title>
<style>body{font-family:sans-serif;max-width:420px;margin:24px auto;padding:0 16px}
input{width:100%;padding:10px;margin:6px 0 14px;font-size:16px;box-sizing:border-box}
input[type=checkbox]{width:auto;margin:0 8px 0 0}
select{width:100%;padding:10px;margin:6px 0 14px;font-size:16px}
button{width:100%;padding:12px;font-size:17px}small{color:#666}.r{color:#fff;background:#c22;border:0}</style></head><body>
<h2>TamaPoke Wi-Fi</h2><p>填 Wi-Fi，用来每晚同步 chess.com 的积分和更新天气。</p>
<form method="post" action="/save"><datalist id="redes">{L}</datalist><p><b>Wi-Fi 1</b>{1}</p>
<label>名称</label><input name="ssid" list="redes" autocapitalize="none" autocorrect="off"><label>密码</label><input name="pass" type="password">
<p><b>Wi-Fi 2</b>（可不填）{2}</p>
<label>名称</label><input name="ssid2" list="redes" autocapitalize="none" autocorrect="off"><label>密码</label><input name="pass2" type="password">
<p><b>Wi-Fi 3</b>（可不填）{3}</p>
<label>名称</label><input name="ssid3" list="redes" autocapitalize="none" autocorrect="off"><label>密码</label><input name="pass3" type="password">
<small>点名称框，可以从板子在附近找到的网络里选（隐藏的网络就手动输入）。最多三个，比如家里、学校和手机热点：板子会连能看到的、信号最强的那个。只支持 2.4 GHz：iPhone 热点要打开"最大兼容性"。要在网页上点"同意"才能上网的公共 Wi-Fi（机场、酒店）连不了，板子点不了同意，这时请用手机热点。</small><br><br>
<label>城市（可不填）</label>
<input name="city" maxlength="60" placeholder="例如：上海，或 Lyon, France">
<small>用来设定时钟的时区和天气的地点。有重名的城市，可以在逗号后面加上省、州或国家（Springfield, IL）。现在：{P}</small><br><br>
<label>chess.com 用户名（可不填）</label>
<input name="chess" maxlength="25" autocapitalize="none" autocorrect="off" spellcheck="false">
<small>用来把 chess.com 上的对局换成积分。第一次同步（或换了用户名后）只记录当前成绩，不补发以前的分。</small><br><br>
<label><input type="checkbox" name="easy" value="1"{E}>轻松地区</label><br>
<small>想玩得快一点：一个地区登记 10 只宝可梦，下一个地区就开放，不用把普通和稀有的都登记齐。之后再取消，已经开放的地区也不会关上。</small><br><br>
<p><b>Pokémon GO Plus</b></p>{D}
<label><input type="checkbox" name="pgc" value="1"{C}>自动捕捉宝可梦</label><br>
<label><input type="checkbox" name="pgs" value="1"{S}>自动转动补给站</label><br>
<label><input type="checkbox" name="pgl" value="1"{LED}>IO18 上的 LED</label><br>
<small>GO Plus 打开时自己做的事（在 GO PLUS 页面打开它）。设备列表来自 SD 卡上的 secrets.csv。LED：只有在背面排针上接了 LED 才需要；GO Plus 打开时亮，亮度在 GO PLUS 页面用滑条调。</small><br><br><input type="hidden" name="pg" value="1">
<label>Stack-chan 语音控制（可选）</label>
<input name="mcp" placeholder="wss://api.xiaozhi.me/mcp/?token=...">
<small>只有 Stack-chan 或其他小智语音设备才需要：把它 App 里 MCP 页面的接入点地址粘贴到这里。没有就留空。</small><br><br>
<small>不改的项留空就行（会保留原来的）。要删掉某个 Wi-Fi（在它的名称里填）、城市、chess.com 用户名或语音控制地址，填一个减号 -</small><br><br>
<button>保存</button><input type="hidden" name="ptz" id="ptz"></form>
<hr style="margin:28px 0"><p><b>重新开始</b></p>
<small>清除当前的游戏、牧场、相册和好友，重新选择初始宝可梦。清除前会再问一次。</small><br><br>
<form method="post" action="/reset"><button class="r">重置 TamaPoke…</button></form>
<script>try{document.getElementById("ptz").value=Intl.DateTimeFormat().resolvedOptions().timeZone||""}catch(e){}</script>
</body></html>)";

// /save responses, in Lang order (EN, ZH); the others, nullptr: English is used
static const char *const MSG_CHESS[LANG_COUNT] = {
  "<meta charset=utf-8><p>A chess.com username has only letters, numbers, _ and - (3 to 25 of them). "
  "Please go back and fix it.</p>",
  "<meta charset=utf-8><p>chess.com 用户名只能有字母、数字、_ 和 -（3 到 25 个），请返回重填。</p>",
};
static const char *const MSG_BAD[LANG_COUNT] = {
  "<meta charset=utf-8><p>Something isn't right. Please go back and try again.</p>",
  "<meta charset=utf-8><p>填的不对，请返回重填。</p>",
};
static const char *const MSG_SAVED[LANG_COUNT] = {
  "<meta charset=utf-8><h2>Saved</h2><p>You can leave this hotspot now.</p>",
  "<meta charset=utf-8><h2>已保存</h2><p>可以断开这个热点了。</p>",
};
// the reset's question. {B}: the backup on the card; {N}: the number that confirms it
static const char *const MSG_RESET[LANG_COUNT] = {
  R"(<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>TamaPoke</title><style>body{font-family:sans-serif;max-width:420px;margin:24px auto;padding:0 16px}
button{width:100%;padding:12px;margin:6px 0;font-size:17px}.r{color:#fff;background:#c22;border:0}</style>
<h2>Reset TamaPoke?</h2>
<p><b>Erased:</b> your companion, Pok&eacute;dex, points, bag, medals and badges; every Pok&eacute;mon in the farm; the album; and your friends, with their photos and mail.</p>
<p><b>Kept:</b> the backup, secrets.csv, Wi-Fi and the settings.</p>
<p>{B}</p><p><b>The farm, the album and the friend photos are not part of the backup: they can't be recovered.</b></p>
<form method="post" action="/reset"><input type="hidden" name="ok" value="{N}"><button class="r">Erase and restart</button></form>
<form method="get" action="/"><button>Cancel</button></form>)",
  R"(<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>TamaPoke</title><style>body{font-family:sans-serif;max-width:420px;margin:24px auto;padding:0 16px}
button{width:100%;padding:12px;margin:6px 0;font-size:17px}.r{color:#fff;background:#c22;border:0}</style>
<h2>要重置 TamaPoke 吗？</h2>
<p><b>会清除：</b>现在的伙伴、图鉴、积分、背包、奖牌和徽章，牧场里的所有宝可梦，相册，以及好友（包括合影和信件）。</p>
<p><b>会保留：</b>备份、secrets.csv、Wi-Fi 和各项设置。</p>
<p>{B}</p><p><b>备份里没有牧场、相册和合影：清除后无法恢复。</b></p>
<form method="post" action="/reset"><input type="hidden" name="ok" value="{N}"><button class="r">清除并重启</button></form>
<form method="get" action="/"><button>取消</button></form>)",
};
static const char *const MSG_RESET_OK[LANG_COUNT] = {
  "<meta charset=utf-8><h2>Reset done</h2><p>The board is restarting: choose your starter on its screen.</p>",
  "<meta charset=utf-8><h2>已重置</h2><p>板子正在重启，请在屏幕上选择初始宝可梦。</p>",
};
static const char *const MSG_RESET_BAD[LANG_COUNT] = {
  "<meta charset=utf-8><h2>Reset failed</h2><p>Your game was kept, but some of the farm, album or friends may already be erased. "
  "Check the SD card and try again.</p>",
  "<meta charset=utf-8><h2>重置失败</h2><p>游戏还在，但牧场、相册或好友可能已清除了一部分。请检查 SD 卡后再试。</p>",
};
static const char *msgLang(const char *const *m) { return m[gLang] ? m[gLang] : m[LANG_EN]; }

// easy regions (issue #13): the checkbox shows as the game has it and stays as they leave it
static bool easyPortal = false;

// the page with each network marked if one is already saved (without saying which)
// the visible networks, for the portal's list: <option>s already escaped (anyone can set a network
// name); scanearCerca() fills them when opening the portal
static String redesCerca;

static void paginaPortal() {
  String page(gLang == LANG_ZH ? PAGINA_ZH : PAGINA_EN);
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) {
    char marca[4] = { '{', (char)('1' + i), '}', 0 };
    page.replace(marca, credGet(KEY_SSID[i]).length() ? (gLang == LANG_ZH ? "（已保存）" : " - saved") : "");
  }
  String q = lugarGet("q"), lugar = lugarGet("name");
  bool zh = gLang == LANG_ZH;
  if (q.length()) {
    lugar = htmlEsc(q) + (zh ? "（联网后查找）" : " (looked up once the board is online)");
  } else if (lugar.length()) {
    Preferences p;
    p.begin("place", true);
    uint8_t como = p.getUChar("auto", 0);
    p.end();
    if (como == 1) lugar = htmlEsc(lugar) + (zh ? "（按网络自动定位）" : " (found from your internet connection)");
    else if (como == 2) lugar = htmlEsc(lugar) + (zh ? "（按手机的时区）" : " (from your phone's time zone)");
    else lugar = htmlEsc(lugar);
  } else {
    lugar = WX_DEFAULT_PLACE ? (zh ? "纽约，联网后自动定位" : "New York, until the board finds where it is online")
                             : (zh ? "固件里的默认地点" : "the built-in default");
  }
  page.replace("{P}", lugar);
  page.replace("{E}", easyPortal ? " checked" : "");
  // Pokemon GO Plus: the devices in secrets.csv (read from the SD now; names are the user's, so escaped)
  String dev;
  int n = pgpDeviceCount();
  if (n > 0) {
    dev = zh ? "<label>设备</label><select name=\"pgd\">" : "<label>Device</label><select name=\"pgd\">";
    for (int i = 0; i < n; i++) {
      dev += "<option value=\"" + String(i) + "\"" + (i == pgpDevice() ? " selected>" : ">");
      dev += htmlEsc(pgpDeviceName(i)) + " (" + pgpDeviceAdvName(i) + ")</option>";
    }
    dev += "</select>";
  } else {
    dev = zh ? "<small>SD 卡上没有 secrets.csv。</small><br>" : "<small>No secrets.csv on the SD card.</small><br>";
  }
  page.replace("{D}", dev);
  page.replace("{C}", pgpAutoCatch() ? " checked" : "");
  page.replace("{S}", pgpAutoSpin() ? " checked" : "");
  page.replace("{LED}", pgpLed() ? " checked" : "");
  page.replace("{L}", redesCerca);
  server->send(200, "text/html; charset=utf-8", page);
}

static void paginaGuardado() {
  String ssid[WIFI_SLOTS], pass[WIFI_SLOTS];
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) {
    ssid[i] = server->arg(KEY_SSID[i]);
    pass[i] = server->arg(KEY_PASS[i]);
    ssid[i].trim();
  }
  String mcp = server->arg("mcp");
  String chess = server->arg("chess");
  String city = server->arg("city");
  String ptz = server->arg("ptz");
  mcp.trim();
  chess.trim();
  city.replace("，", ",");  // the Chinese comma: the geocoder only understands the normal one
  city.trim();
  char usuario[CHESS_USER_MAX + 1] = "";
  if (chess.length() && chess != "-" && !chessNormUser(chess.c_str(), usuario, sizeof(usuario))) {
    server->send(400, "text/html; charset=utf-8", msgLang(MSG_CHESS));
    return;
  }
  // how the networks end up: "-" deletes it, a name sets it, empty leaves it as it was;
  // at least one has to remain
  bool quedaRed = false, mal = false;
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) {
    if (ssid[i].length() > 32 || pass[i].length() > 64) mal = true;
    if (ssid[i] != "-" && (ssid[i].length() || credGet(KEY_SSID[i]).length())) quedaRed = true;
  }
  if (mal || !quedaRed || mcp.length() > 400 || city.length() > 180 ||
      (mcp.length() > 1 && !mcp.startsWith("wss://") && !mcp.startsWith("ws://"))) {
    server->send(400, "text/html; charset=utf-8", msgLang(MSG_BAD));
    return;
  }
  Preferences p;
  p.begin("wifi", false);
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) {
    if (ssid[i] == "-") {
      p.remove(KEY_SSID[i]);
      p.remove(KEY_PASS[i]);
    } else if (ssid[i].length()) {
      p.putString(KEY_SSID[i], ssid[i]);
      p.putString(KEY_PASS[i], pass[i]);
    }
  }
  if (mcp == "-") p.remove("mcp");
  else if (mcp.length()) p.putString("mcp", mcp);
  p.end();
  if (chess == "-") chessSaveUser("");  // config_private.h's applies again (if there is one)
  else if (usuario[0]) chessSaveUser(usuario);
  if (city.length()) {
    p.begin("place", false);
    if (city == "-") {  // back to config.h's location
      p.clear();
      wallClearCityOffset();
    } else {
      p.putString("q", city);  // looked up when connecting (buscarLugar)
    }
    p.end();
  }
#if WX_DEFAULT_PLACE
  if (zoneOk(ptz.c_str())) {  // the phone's: the time for boards without a location of their own
    p.begin("place", false);
    if (p.getString("ptz", "") != ptz) p.putString("ptz", ptz);
    p.end();
  }
#endif
  easyPortal = server->arg("easy") == "1";  // the checkbox: unticked it doesn't arrive
  if (server->hasArg("pg")) {  // the GO Plus section was on the form (an old page without it changes nothing)
    bool c = server->arg("pgc") == "1", s = server->arg("pgs") == "1";
    if (c != pgpAutoCatch()) pgpSetAutoCatch(c);
    if (s != pgpAutoSpin()) pgpSetAutoSpin(s);
    pgpSetLed(server->arg("pgl") == "1");
    if (server->hasArg("pgd")) {
      int d = server->arg("pgd").toInt();
      if (d >= 0 && d < PGP_MAX_DEVICES) pgpSetDevice(d);  // restarts the radio if it's on and changed
    }
  }
  server->send(200, "text/html; charset=utf-8", msgLang(MSG_SAVED));
  guardado = true;
}

// POST /reset: the first time it asks, and only the answer to that question (its number) erases. Asked
// by the board and not with confirm(): the phones' sign-in window doesn't always show it
static bool (*resetFn)() = nullptr;
static uint32_t resetNum = 0;
static bool resetHecho = false;

static void paginaReset() {
  if (resetNum && resetFn && server->arg("ok") == String(resetNum)) {
    resetNum = 0;  // reloading the page doesn't repeat it
    if (!resetFn()) {
      server->send(500, "text/html; charset=utf-8", msgLang(MSG_RESET_BAD));
      return;
    }
    resetHecho = guardado = true;
    server->send(200, "text/html; charset=utf-8", msgLang(MSG_RESET_OK));
    return;
  }
  while (!(resetNum = esp_random())) {}
  bool zh = gLang == LANG_ZH;
  String b;
  uint32_t bk;
  if (!sdReady) {
    b = zh ? "没有 SD 卡：卡上的牧场和相册不会被清除。" : "There is no SD card in the board: a farm and album stored on a card won't be erased.";
  } else if (backupInfo(bk)) {
    char d[16];
    time_t t = bk;
    struct tm tm;
    gmtime_r(&t, &tm);  // wall time, like the RTC
    strftime(d, sizeof(d), "%Y-%m-%d", &tm);
    b = zh ? String("备份日期：") + d + "。可以在选择初始宝可梦的画面恢复。新游戏登记到第二只宝可梦后，每日备份会覆盖它。"
           : String("Backup from ") + d + ": the starter screen offers to restore it. The new game's daily backup "
             "replaces it once a second Pok&eacute;mon is registered.";
  } else {
    b = zh ? "SD 卡上没有备份：现在的游戏无法恢复。" : "There is no backup on the SD card: the current game can't be recovered.";
  }
  String page(msgLang(MSG_RESET));
  page.replace("{B}", b);
  page.replace("{N}", String(resetNum));
  server->send(200, "text/html; charset=utf-8", page);
}

// Scan before opening the access point: afterwards, a sweep would cut off the phone
static void escanearCerca() {
  redesCerca = "";
  WiFi.mode(WIFI_STA);
  int16_t n = WiFi.scanNetworks();  // 2-3 s
  if (n > 40) n = 40;
  if (n > 0) {
    String nombre[40];
    const char *vistas[40];
    int16_t rssi[40];
    for (int16_t i = 0; i < n; i++) {
      nombre[i] = WiFi.SSID(i);
      vistas[i] = nombre[i].c_str();
      rssi[i] = (int16_t)WiFi.RSSI(i);
    }
    uint8_t orden[20];
    uint8_t m = wifiNearby(vistas, rssi, n, orden, sizeof(orden));
    for (uint8_t k = 0; k < m; k++) redesCerca += "<option value=\"" + htmlEsc(nombre[orden[k]]) + "\">";
    Serial.printf("portal: %u networks nearby\n", m);
  }
  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
}

static void portalCleanup() {
  if (server) { server->stop(); delete server; server = nullptr; }
  if (dns) { dns->stop(); delete dns; dns = nullptr; }
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
}

static void mcpStop();

void wifiPortalStart(bool easyRegions, bool (*onReset)()) {
  easyPortal = easyRegions;
  resetFn = onReset;
  resetNum = 0;
  resetHecho = false;
  netLock();  // waits for the network task to let go of the radio
  portalOn = true;
  mcpStop();
  phoneStepsStop();  // the portal uses port 80
  WiFi.disconnect(true);
  netUnlock();
  portalCleanup();
  escanearCerca();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_AP_NAME);
  dns = new DNSServer();
  dns->start(53, "*", WiFi.softAPIP());  // any domain -> the page (captive portal)
  server = new WebServer(80);
  server->on("/save", HTTP_POST, paginaGuardado);
  server->on("/reset", HTTP_POST, paginaReset);
  server->onNotFound(paginaPortal);
  server->begin();
  guardado = false;
  portalHasta = millis() + PORTAL_MS;
}

bool wifiPortalActive() { return server != nullptr; }
bool wifiPortalEasy() { return easyPortal; }
bool wifiPortalReset() { return resetHecho; }

bool wifiPortalLoop() {
  if (!server) return false;
  dns->processNextRequest();
  server->handleClient();
  if ((int32_t)(millis() - portalHasta) > 0) wifiPortalStop();
  return guardado;
}

static volatile bool wxNow = true;  // ask for the weather on the next pass

static volatile bool redBuscada = false;  // already checked where the connection is (buscarPorRed)

void wifiPortalStop() {
  portalCleanup();
  portalOn = false;
  wxNow = true;  // new network (or the same one): weather right away
  redBuscada = false;  // and, without a location of its own, where that network is (buscarPorRed)
}

// the Meet page (ESP-NOW, link.cpp) needs the radio on a fixed channel: like the portal,
// the home stuff (Stack-chan, the phone server) stops and it disconnects. The network task doesn't
// reconnect until netRadioGive
void netRadioTake() {
  netLock();
  linkOn = true;
  mcpStop();
  phoneStepsStop();
  WiFi.disconnect(true);
  netUnlock();
}

void netRadioGive() { linkOn = false; }  // link.cpp already turned off Wi-Fi: the task reconnects by itself

// The main loop is about to sleep the CPU (light sleep). Wi-Fi can't take it: the radio is left without a
// clock in the middle of a connection and the network timeouts stop running. It only sleeps with the radio
// off, and with the lock held so the network task doesn't turn it on meanwhile.
bool netSleepTake() {
  if (netMx && xSemaphoreTake(netMx, 0) != pdTRUE) return false;  // someone has the radio
  if (WiFi.getMode() == WIFI_OFF) return true;
  netUnlock();
  return false;
}
void netSleepGive() { netUnlock(); }

// ---------- connection ----------

static volatile bool usbPower = false;
void netSetUsb(bool usb) { usbPower = usb; }
static volatile bool awakeOnline = false;  // on battery: the board is awake (power.h netStayOnline)
void netSetAwake(bool awake) { awakeOnline = awake; }
bool netRadioOn() { return WiFi.getMode() != WIFI_OFF; }
// with USB the radio stays on: Stack-chan (if there's an MCP endpoint) can talk at
// any moment and the phone can send the steps; on battery it only connects for a moment
// connected and listening (the phone, Stack-chan): with USB, or on battery while the board is awake
static bool keepOnline() { return usbPower || awakeOnline; }

static int8_t redBuena = -1;  // slot of the last network it connected to (in RAM)

static bool probarRed(const String &ssid, const String &pass, uint32_t ms) {
  WiFi.begin(ssid.c_str(), pass.c_str());
  for (uint32_t t = 0; t < ms && WiFi.status() != WL_CONNECTED; t += 100) delay(100);
  if (WiFi.status() == WL_CONNECTED) return true;
  WiFi.disconnect();
  return false;
}

static bool conectar() {
  if (WiFi.status() == WL_CONNECTED) return true;
  String ssid[WIFI_SLOTS], pass[WIFI_SLOTS];
  uint8_t guardadas = 0, unica = 0;
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) {
    ssid[i] = credGet(KEY_SSID[i]);
    pass[i] = credGet(KEY_PASS[i]);
    if (ssid[i].length()) {
      guardadas++;
      unica = i;
    }
  }
  if (!guardadas) return false;
  WiFi.mode(WIFI_STA);
  if (guardadas == 1) {  // only one: as always, without scanning (also works for a hidden network)
    if (!probarRed(ssid[unica], pass[unica], 15000)) return false;
    redBuena = (int8_t)unica;
    return true;
  }
  // several: scan (about 2-3 s) and try the visible ones, from strongest to weakest signal
  int16_t n = WiFi.scanNetworks();
  if (n < 0) n = 0;
  if (n > 32) n = 32;
  String vistas[32];
  const char *seen[32];
  int16_t rssi[32];
  for (int16_t j = 0; j < n; j++) {
    vistas[j] = WiFi.SSID(j);
    seen[j] = vistas[j].c_str();
    rssi[j] = (int16_t)WiFi.RSSI(j);
  }
  WiFi.scanDelete();
  // which saved networks are visible and how strong (no names in the log)
  Serial.printf("wifi: scan %d networks;", n);
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) {
    if (!ssid[i].length()) continue;
    int16_t mejor = INT16_MIN;
    for (int16_t j = 0; j < n; j++)
      if (vistas[j] == ssid[i] && rssi[j] > mejor) mejor = rssi[j];
    if (mejor == INT16_MIN) Serial.printf(" network %u not visible;", i + 1);
    else Serial.printf(" network %u %d dBm;", i + 1, mejor);
  }
  Serial.println();
  const char *saved[WIFI_SLOTS];
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) saved[i] = ssid[i].c_str();
  uint8_t orden[WIFI_SLOTS];
  uint8_t m = wifiOrder(saved, seen, rssi, n, redBuena, orden);
  for (uint8_t k = 0; k < m; k++) {
    if (probarRed(ssid[orden[k]], pass[orden[k]], 12000)) {
      redBuena = (int8_t)orden[k];
      Serial.printf("wifi: connected (network %u of %u)\n", orden[k] + 1, guardadas);  // no names
      return true;
    }
  }
  return false;
}

static void desconectarSiSobra() {
  if (keepOnline()) return;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

// real time over NTP. Returns UTC and leaves the RTC on local time (the firmware
// stores local "wall" time as an epoch, see rtcbat.cpp)
static time_t ponerEnHora() {
  configTzTime("UTC0", "pool.ntp.org", "time.google.com");  // TZ stays UTC (rtcbat.cpp relies on it)
  time_t utc = 0;
  for (int i = 0; i < 100 && (utc = time(nullptr)) < 1700000000; i++) delay(100);
  if (utc < 1700000000) return 0;
  rtcSetEpoch(wallFromUtc((uint32_t)utc));  // with the city's offset or config.h's zone (walltime.cpp)
  return utc;
}

static bool bajarJson(const String &url, JsonDocument &doc, JsonDocument *filtro) {
  WiFiClientSecure cliente;
  cliente.setInsecure();  // public, read-only data
  HTTPClient http;
  http.useHTTP10(true);   // no "chunked": ArduinoJson reads straight from the stream
  // chess.com asks for the user-agent to say how to contact whoever made it (public API, since 2023)
  http.setUserAgent("TamaPoke/2026.11 (+https://github.com/kriogenic/TamaPoke)");
  if (!http.begin(cliente, url)) return false;
  // only the server goes in the log: neither the query (the city, the coordinates) nor the path (chess.com's
  // carries the username)
  int h0 = url.indexOf("://");
  h0 = h0 < 0 ? 0 : h0 + 3;
  int h1 = url.indexOf('/', h0), q = url.indexOf('?', h0);
  if (h1 < 0 || (q >= 0 && q < h1)) h1 = q;
  String sitio = h1 < 0 ? url.substring(h0) : url.substring(h0, h1);
  int code = http.GET();
  bool ok = false;
  if (code == 200) {
    // It's downloaded whole into PSRAM and then parsed: reading straight from the TLS stream,
    // ArduinoJson saw the end too early (IncompleteInput) as soon as
    // the next chunk was slow to arrive.
    int len = http.getSize();  // -1 if the server doesn't send Content-Length
    size_t cap = len > 0 ? (size_t)len : 600000;
    char *buf = (char *)ps_malloc(cap + 1);
    size_t n = 0;
    if (buf) {
      WiFiClient *st = http.getStreamPtr();  // null if they already closed without sending anything
      uint32_t t = millis();
      while (st && (len < 0 || n < (size_t)len) && n < cap && millis() - t < 20000) {
        int a = st->available();
        size_t r = a > 0 ? st->readBytes(buf + n, min((size_t)a, cap - n)) : 0;
        if (r > 0) {
          n += r;
          t = millis();
        } else if (a > 0) {
          delay(5);  // it said there was something and gave nothing: without this it spun endlessly
        } else if (!st->connected()) {
          break;
        } else {
          delay(5);
        }
      }
      buf[n] = 0;
      DeserializationError e = filtro
          ? deserializeJson(doc, buf, n, DeserializationOption::Filter(*filtro))
          : deserializeJson(doc, buf, n);
      ok = !e;
      Serial.printf("downloaded %u/%d bytes %s%s\n", (unsigned)n, len, sitio.c_str(), e ? " (bad json)" : "");
      if (e) Serial.printf("json: %s\n", e.c_str());
      free(buf);
    }
  } else {
    Serial.printf("http %d %s\n", code, sitio.c_str());
  }
  http.end();
  return ok;
}

// ---------- chess ----------

uint32_t chessSyncDay() {
  Preferences p;
  p.begin("chess", true);
  uint32_t d = p.getUInt("sday", 0);
  p.end();
  return d;
}

static bool chessSyncLocked(Pet &pet, ChessReport &rep) {
  rep = ChessReport();
  char usuario[CHESS_USER_MAX + 1];
  if (!chessAccount(usuario, sizeof(usuario))) {  // neither in the portal nor in config_private.h
    Serial.println("sync: no chess.com user");
    return false;
  }
  if (!conectar()) {
    Serial.println("sync: no wi-fi");
    desconectarSiSobra();
    return false;
  }
  time_t utc = ponerEnHora();
  uint32_t pared = rtcEpoch();
  pet.setClock(pared);  // corrected time, without applying progression
  ChessState st;
  chessLoad(st);
  bool ok = utc != 0;
  // first time (or new account): only the marks are noted and counting starts from
  // today's local midnight
  if (ok && chessPrepare(st, usuario, CHESS_USER, (uint32_t)utc - (pared % 86400)))
    Serial.println("sync: new account, taking the marks again");

  String base = String("https://api.chess.com/pub/player/") + usuario;
  JsonDocument stats;
  ok = ok && bajarJson(base + "/stats", stats, nullptr);
  if (ok) chessScoreStats(stats.as<JsonVariantConst>(), st, rep);

  // monthly archives from the watermark's one up to the current one (UTC)
  if (ok) {
    JsonDocument filtro;
    chessArchiveFilter(filtro);
    time_t desde = st.watermark;
    struct tm a, b;
    gmtime_r(&desde, &a);
    gmtime_r(&utc, &b);
    int y = a.tm_year + 1900, m = a.tm_mon + 1;
    int yFin = b.tm_year + 1900, mFin = b.tm_mon + 1;
    for (int n = 0; n < 3 && ok && (y < yFin || (y == yFin && m <= mFin)); n++) {
      char url[24];
      snprintf(url, sizeof(url), "/games/%04d/%02d", y, m);
      JsonDocument mes;
      ok = bajarJson(base + url, mes, &filtro);
      if (ok) chessScoreArchive(mes.as<JsonVariantConst>(), st, rep);
      if (ok) chessArchiveDone(st, y, m, yFin, mFin);  // closed month: next time, from the following one
      if (++m > 12) { m = 1; y++; }
    }
  }
  desconectarSiSobra();
  if (!ok) return false;

  chessCommit(st, rep);
  if (rep.total() > 0) {
    pet.chessPtsTotal += rep.total();
    pet.earn(rep.total(), PT_CHESS);  // into the points book as chess
  }
  pet.chessMedals(rep.wins, rep.newBestRapid || rep.newBestDaily || rep.hundreds ||
                                rep.newTactics || rep.newRush);
  // the points to NVS before the watermark: if the power goes in between, at most they're counted
  // again; the other way round (watermark saved, points not yet written) they were lost forever
  pet.flushSave();
  chessSave(st);
  chessSaveReport(rep, pared / 86400);
  Preferences p;
  p.begin("chess", false);
  p.putUInt("sday", pared / 86400);
  p.end();
  Serial.printf("sync: %u games, %u wins, +%ld (records +%ld) -> %ld points\n", rep.games,
                rep.wins, (long)rep.total(), (long)rep.bonusPts, (long)pet.points);
  return true;
}

bool chessSync(Pet &pet, ChessReport &rep) {
  netLock();
  bool ok = chessSyncLocked(pet, rep);
  netUnlock();
  return ok;
}

// ---------- time over NTP (at boot and every hour, together with the weather) ----------
//
// Without touching TZ (see walltime.h): only the received UTC is noted and the main
// loop corrects the clock (netTimeTake). The chess sync asks for the
// time on its own (ponerEnHora); the time notice serves both.
static portMUX_TYPE ntpMux = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t ntpUtc = 0, ntpMs = 0, ntpCount = 0;
static uint32_t ntpTaken = 0;

static void horaRecibida(struct timeval *tv) {
  portENTER_CRITICAL(&ntpMux);
  ntpUtc = (uint32_t)tv->tv_sec;
  ntpMs = millis();
  ntpCount++;
  portEXIT_CRITICAL(&ntpMux);
}

// with the network already connected: asks for the time and waits for the answer (up to 5 s)
static void pedirHora() {
  sntp_set_time_sync_notification_cb(horaRecibida);
  if (!esp_sntp_enabled()) {
    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "pool.ntp.org");
    esp_sntp_setservername(1, "time.google.com");
    esp_sntp_init();
  } else {
    esp_sntp_restart();
  }
  uint32_t antes = ntpCount, t0 = millis();
  while (ntpCount == antes && millis() - t0 < 5000) delay(50);
}

bool netTimeTake(uint32_t &utc) {
  portENTER_CRITICAL(&ntpMux);
  bool nueva = ntpCount != ntpTaken;
  ntpTaken = ntpCount;
  uint32_t u = ntpUtc, ms = ntpMs;
  portEXIT_CRITICAL(&ntpMux);
  if (!nueva) return false;
  utc = u + (millis() - ms) / 1000;  // what has passed since it arrived
  return true;
}

// ---------- weather ----------

static portMUX_TYPE wxMux = portMUX_INITIALIZER_UNLOCKED;
static Weather gWx;
static uint32_t gWxMs = 0;

Weather weatherNow() {
  portENTER_CRITICAL(&wxMux);
  Weather w = gWx;
  uint32_t at = gWxMs;
  portEXIT_CRITICAL(&wxMux);
  if (w.valid && millis() - at > WX_STALE_MS) w.valid = false;
  return w;
}

void weatherRefresh() { wxNow = true; }

// the portal's new city: it's looked up and what's found is saved; its offset arrives with the
// weather, right after. Without a network or if the service doesn't answer, it stays pending
static volatile uint8_t lugarAviso = 0;  // for the main loop: 1 = set, 2 = not found

uint8_t netPlaceNews() {
  uint8_t a = lugarAviso;
  lugarAviso = 0;
  return a;
}

// what was found (p open for writing); the offset arrives with the weather, right after
static void guardarLugar(Preferences &p, const Place &pl, uint8_t como) {
  p.putString("name", pl.name);
  p.putString("lat", pl.lat);
  p.putString("lon", pl.lon);
  p.putString("tz", pl.tz);
  p.putUChar("auto", como);
  p.remove("off");  // the previous location's no longer applies
  wallClearCityOffset();
}

// Open-Meteo's geocoder: -1 = didn't answer, 0 = no such place, 1 = found
static int8_t geocodificar(const char *nombre, Place &pl) {
  static char enc[560];  // up to 180 bytes, each as %XX
  urlEncode(nombre, enc, sizeof(enc));
  String url = String("https://geocoding-api.open-meteo.com/v1/search?count=1&format=json&language=") +
               (gLang == LANG_ZH ? "zh" : "en") + "&name=" + enc;
  JsonDocument doc;
  if (!bajarJson(url, doc, nullptr)) return -1;
  return placeParse(doc.as<JsonVariantConst>(), pl) ? 1 : 0;
}

static void buscarLugar() {
  String q = lugarGet("q");
  if (!q.length()) return;
  Place pl;
  int8_t r = geocodificar(q.c_str(), pl);
  if (r < 0) return;
  bool ok = r > 0;
  Preferences p;
  p.begin("place", false);
  p.remove("q");
  if (ok) guardarLugar(p, pl, 0);
  p.end();
  lugarAviso = ok ? 1 : 2;
  Serial.printf("place: %s\n", ok ? "set" : "not found");  // without the name
}

// No location of its own in config.h (the web installer) and no typed city: the internet
// connection's, by IP (ipapi.co: city, coordinates and zone; it sees the IP, like every
// service the board calls). The provider's internet exit may be far away,
// even in another zone (in testing, one hour off): if the zone isn't the phone's, the
// weather comes from the city that names the phone's zone and the time, from that zone. Once per
// boot and again after closing the portal (it may be another network); if it fails, with the next weather
static void buscarPorRed() {
#if WX_DEFAULT_PLACE
  if (redBuscada || lugarGet("q").length()) return;
  Preferences p;
  p.begin("place", true);
  bool escrita = p.isKey("lat") && p.getUChar("auto", 0) == 0;
  p.end();
  if (escrita) {  // the portal's city wins
    redBuscada = true;
    return;
  }
  String ptz = lugarGet("ptz");
  JsonDocument doc;
  Place pl;
  bool hay = bajarJson("https://ipapi.co/json/", doc, nullptr) && placeFromIp(doc.as<JsonVariantConst>(), pl);
  uint8_t como = 1;
  if (ptz.length() && (!hay || ptz != pl.tz)) {
    char ciudad[40];
    zoneCity(ptz.c_str(), ciudad, sizeof(ciudad));
    Place zc;
    if (geocodificar(ciudad, zc) > 0 && ptz == zc.tz) {
      pl = zc;
      hay = true;
      como = 2;
    } else if (hay) {
      snprintf(pl.tz, sizeof(pl.tz), "%s", ptz.c_str());  // the connection's place, the phone's time
    }
  }
  if (!hay) {
    Serial.println("place: the connection doesn't say where it is");
    return;
  }
  redBuscada = true;
  if (lugarGet("name") == pl.name && lugarGet("tz") == pl.tz) return;  // the usual one: its offset stays
  p.begin("place", false);
  guardarLugar(p, pl, como);
  p.end();
  lugarAviso = 1;
  Serial.printf("place: set from %s\n", como == 2 ? "the phone's zone" : "the connection");  // without the name
#endif
}

static bool bajarTiempo() {
  String lat = lugarGet("lat"), lon = lugarGet("lon"), tz = lugarGet("tz");
  bool lugar = lat.length() && lon.length() && tz.length();
  String ptz = WX_DEFAULT_PLACE ? lugarGet("ptz") : String();
  if (!lugar) {  // config.h's; with the phone's zone, if there is one (the time, at least, right)
    lat = WX_LAT;
    lon = WX_LON;
    tz = ptz.length() ? ptz : String(WX_TZ);
  }
  bool ciudad = lugar || ptz.length();  // the time comes from the offset the weather brings
  tz.replace("/", "%2F");  // WX_TZ already comes like this
  String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + lat + "&longitude=" + lon +
               "&current=weather_code,temperature_2m&daily=sunrise,sunset&timezone=" + tz + "&forecast_days=1";
  JsonDocument doc;
  Weather w;
  if (!bajarJson(url, doc, nullptr) || !weatherParse(doc.as<JsonVariantConst>(), w)) return false;
  if (ciudad && w.utcOffset != INT32_MIN) {  // the city's time, with today's daylight saving
    wallSetCityOffset(w.utcOffset);
    Preferences p;
    p.begin("place", false);
    if (p.getInt("off", INT32_MIN) != w.utcOffset) p.putInt("off", w.utcOffset);  // only if it changes (flash)
    p.end();
  }
  portENTER_CRITICAL(&wxMux);
  gWx = w;
  gWxMs = millis();
  portEXIT_CRITICAL(&wxMux);
  Serial.printf("weather: %u %dC sun %d-%d\n", w.kind, w.tempC, w.sunriseMin, w.sunsetMin);
  return true;
}

// ---------- Stack-chan (xiaozhi MCP over WebSocket) ----------
//
// xiaozhi.me's endpoint is a WebSocket carrying MCP JSON-RPC
// messages, one per text frame. The board acts as the MCP server:
// it answers initialize, tools/list and tools/call (and ping).

static WebSocketsClient *ws = nullptr;
static volatile bool wsUp = false;
static QueueHandle_t cmdQ = nullptr, resQ = nullptr;
#define NET_TEXT 800  // answer for Stack-chan (in Chinese: 3 bytes per character)
struct NetRes {
  uint32_t seq;
  char text[NET_TEXT];
};
static uint32_t cmdSeq = 0;

bool mcpOnline() { return wsUp; }

bool netTakeCommand(NetCmd &c) { return cmdQ && xQueueReceive(cmdQ, &c, 0) == pdTRUE; }

void netGiveResult(uint32_t seq, const char *text) {
  if (!resQ) return;
  NetRes r;
  r.seq = seq;
  strncpy(r.text, text, sizeof(r.text) - 1);
  r.text[sizeof(r.text) - 1] = 0;
  xQueueOverwrite(resQ, &r);
}

// the command runs in the main loop (the one that touches the pet and the screen)
static bool ejecutar(uint8_t tool, uint8_t a, uint8_t b, char *out, size_t cap) {
  NetCmd c = { ++cmdSeq, tool, a, b };
  NetRes r;
  xQueueReset(resQ);
  xQueueOverwrite(cmdQ, &c);
  uint32_t t0 = millis();
  while (millis() - t0 < 3000) {
    if (xQueueReceive(resQ, &r, pdMS_TO_TICKS(100)) == pdTRUE && r.seq == c.seq) {
      strncpy(out, r.text, cap - 1);
      out[cap - 1] = 0;
      return true;
    }
  }
  xQueueReset(cmdQ);
  strncpy(out, "TamaPoke 正忙，等一下再试。", cap - 1);
  out[cap - 1] = 0;
  return false;
}

static void mcpMensaje(const uint8_t *txt, size_t len) {
  JsonDocument in;
  if (deserializeJson(in, (const char *)txt, len)) return;
  JsonVariantConst id = in["id"];
  if (id.isNull()) return;  // notification (notifications/initialized...): not answered
  const char *method = in["method"] | "";
  JsonDocument out;
  out["jsonrpc"] = "2.0";
  out["id"] = id;
  if (!strcmp(method, "initialize")) {
    JsonObject r = out["result"].to<JsonObject>();
    r["protocolVersion"] = in["params"]["protocolVersion"] | "2024-11-05";
    r["capabilities"]["tools"].to<JsonObject>();
    r["serverInfo"]["name"] = "TamaPoke";
    r["serverInfo"]["version"] = "1.0";
  } else if (!strcmp(method, "ping")) {
    out["result"].to<JsonObject>();
  } else if (!strcmp(method, "tools/list")) {
    stackchanToolList(out["result"]["tools"].to<JsonArray>());
  } else if (!strcmp(method, "tools/call")) {
    const char *name = in["params"]["name"] | "";
    int tool = stackchanFind(name, in["params"]["arguments"]);
    if (tool < 0) {
      out["error"]["code"] = -32602;
      out["error"]["message"] = "unknown tool or action";
    } else {
      uint8_t a, b;
      stackchanArgs((uint8_t)tool, in["params"]["arguments"], a, b);
      static char texto[NET_TEXT];  // in the network task, one call at a time
      bool ok = ejecutar((uint8_t)tool, a, b, texto, sizeof(texto));
      Serial.printf("mcp: %s\n", name);
      JsonObject r = out["result"].to<JsonObject>();
      JsonObject c = r["content"].to<JsonArray>().add<JsonObject>();
      c["type"] = "text";
      c["text"] = texto;
      r["isError"] = !ok;
    }
  } else {
    out["error"]["code"] = -32601;
    out["error"]["message"] = "method not found";
  }
  String s;
  serializeJson(out, s);
  ws->sendTXT(s);
}

static void mcpEvento(WStype_t type, uint8_t *payload, size_t len) {
  if (type == WStype_CONNECTED) {
    wsUp = true;
    Serial.println("mcp: connected to xiaozhi");
  } else if (type == WStype_DISCONNECTED) {
    if (wsUp) Serial.println("mcp: disconnected");
    wsUp = false;
  } else if (type == WStype_TEXT) {
    mcpMensaje(payload, len);
  }
}

// "wss://api.xiaozhi.me/mcp/?token=..." -> host, puerto, ruta
static bool mcpStart() {
  String url = credGet("mcp");
  bool ssl = url.startsWith("wss://");
  if (!ssl && !url.startsWith("ws://")) return false;
  String rest = url.substring(ssl ? 6 : 5);
  int slash = rest.indexOf('/');
  String hostPort = slash < 0 ? rest : rest.substring(0, slash);
  String path = slash < 0 ? String("/") : rest.substring(slash);
  uint16_t port = ssl ? 443 : 80;
  int colon = hostPort.indexOf(':');
  String host = hostPort;
  if (colon >= 0) {
    host = hostPort.substring(0, colon);
    port = (uint16_t)hostPort.substring(colon + 1).toInt();
  }
  if (host.length() == 0) return false;
  ws = new WebSocketsClient();
  if (ssl) ws->beginSSL(host.c_str(), port, path.c_str(), "", "");  // no fingerprint: setInsecure
  else ws->begin(host.c_str(), port, path.c_str(), "");
  ws->onEvent(mcpEvento);
  ws->setReconnectInterval(15000);
  ws->enableHeartbeat(30000, 10000, 3);
  Serial.printf("mcp: connecting to %s\n", host.c_str());  // the token isn't printed
  return true;
}

static void mcpStop() {
  if (!ws) return;
  ws->disconnect();
  delete ws;
  ws = nullptr;
  wsUp = false;
}

// ---------- network task ----------

#define NET_STACK 16384  // bytes: TLS (chess.com, the weather, the mail, xiaozhi) runs in this task
static TaskHandle_t netTaskH = nullptr;

static void netTask(void *) {
  uint32_t nextWx = 0, nextJoin = 0;
  for (;;) {
    if (portalOn || linkOn || !wifiHasCreds()) {
      vTaskDelay(pdMS_TO_TICKS(2000));
      continue;
    }
    netLock();
    // again, now with the lock: the portal or Meet may have taken it while we waited
    // (we checked the flags, they were set and they released it to us). Without this the task reconnected to
    // home right when they had just left the radio the way they wanted
    if (portalOn || linkOn) {
      netUnlock();
      vTaskDelay(pdMS_TO_TICKS(2000));
      continue;
    }
    uint32_t now = millis();
    bool keep = keepOnline();
    if (keep) {
      if (WiFi.status() != WL_CONNECTED && (int32_t)(now - nextJoin) >= 0) {
        mcpStop();
        phoneStepsStop();
        if (!conectar()) nextJoin = now + 60000;  // the network isn't there: another try in 1 min
      }
      if (WiFi.status() == WL_CONNECTED) {
        if (!ws) mcpStart();
        if (ws) ws->loop();
        phoneStepsLoop();
        if (mailSyncDue(true)) {  // correo: cada 15 min con USB (o si lo piden)
          if (!ntpCount) pedirHora();  // la hora antes que el correo: las estancias la esperan (clockUnsure)
          mailNetSync();
        }
      }
    } else if (ws || phoneStepsOn() || WiFi.getMode() != WIFI_OFF) {  // no USB: the radio turns off (also if it stayed on without managing to connect)
      mcpStop();
      phoneStepsStop();
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
    }
    // on battery: not in the small hours (the time was already set at midnight with the chess)
    bool madrugada = false;
    if (!usbPower) {
      time_t u = time(nullptr);
      if (u > 1700000000) madrugada = (wallFromUtc((uint32_t)u) / 3600) % 24 < WX_BATT_QUIET_UNTIL;
    }
    if (!wxNow && madrugada && (int32_t)(now - nextWx) >= 0) nextWx = now + 30UL * 60 * 1000;
    if (!keep && mailSyncWanted()) {  // con bateria y piden el correo ya ("立即收发" o algo que sale)
      if (conectar()) {
        if (!ntpCount) pedirHora();
        mailNetSync();
      } else mailSyncCancel();  // sin red: no se reintenta en cada vuelta; lo que sale espera al tiempo (3 h)
      desconectarSiSobra();
    }
    if (wxNow || (int32_t)(now - nextWx) >= 0) {
      wxNow = false;
      bool con = conectar();
      if (con) buscarLugar();  // the portal's new city: the weather already comes from it
      if (con) buscarPorRed();  // or, without a location of its own, where the connection is
      bool ok = con && bajarTiempo();  // before the time: brings the city's offset
      if (con) pedirHora();
      if (con && !keep) mailNetSync();  // on battery, the mail goes with the weather (every 3 h)
      desconectarSiSobra();
      nextWx = millis() + (ok ? (usbPower ? WX_EVERY_MS : WX_EVERY_BATT_MS) : 15UL * 60 * 1000);
    }
    netUnlock();
    vTaskDelay(pdMS_TO_TICKS(ws || phoneStepsOn() ? 10 : 2000));  // with nothing to serve there's no hurry
  }
}

// Each TLS session (chess.com, the weather, the mail, xiaozhi) asks for about 47 KB, and the
// precompiled core (CONFIG_MBEDTLS_INTERNAL_MEM_ALLOC) takes them from internal RAM: with xiaozhi
// connected (USB) and another download at the same time, internal RAM got down to 15 KB. They go to PSRAM,
// as CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC does; only if they don't fit there, to internal RAM.
static void *tlsCalloc(size_t n, size_t size) {
  void *p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
static void tlsFree(void *p) { heap_caps_free(p); }

void netBegin() {
  if (netMx) return;
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);  // before the first TLS connection
  // the credentials are always passed: so Wi-Fi doesn't write them to
  // NVS again on every attempt (with several networks, every change was a flash write)
  WiFi.persistent(false);
  {  // the portal's location (or the connection's): its last offset, until the weather arrives
    Preferences p;
    p.begin("place", false);
#if !WX_DEFAULT_PLACE  // what a firmware without a location of its own left behind: here config.h's wins
    if (p.getUChar("auto", 0)) p.clear();
    p.remove("ptz");
    if (!p.isKey("lat")) p.remove("off");
#endif
    int32_t off = p.getInt("off", INT32_MIN);
    if (off != INT32_MIN) wallSetCityOffset(off);
    p.end();
  }
  netMx = xSemaphoreCreateMutex();
  cmdQ = xQueueCreate(1, sizeof(NetCmd));
  resQ = xQueueCreate(1, sizeof(NetRes));
  xTaskCreatePinnedToCore(netTask, "net", NET_STACK, nullptr, 1, &netTaskH, 0);
}

uint32_t netStackFree() { return netTaskH ? (uint32_t)uxTaskGetStackHighWaterMark(netTaskH) : 0; }
