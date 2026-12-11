// Text: size, cursor, Chinese font and measuring.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

// ---------- text: size and cursor (ready for CJK fonts) ----------
// The classic font anchors the cursor at the TOP CORNER of the text, and the 74
// Y coordinates in the code are written that way. U8g2 fonts anchor it at the
// BASELINE (drawChar does curY = y - baseline*size), so when changing
// font all the text would move up. setCur() compensates for that difference in a single
// place, so Y keeps meaning "top" with any font.
//
// setSize() exists only because the library has textsize_x protected and setCur()
// needs to know the active scale to multiply the ascent.
//
// With the classic font gFontAscent is 0, so setCur(x,y) is exactly
// setCur(x,y): this doesn't move a pixel in the current six languages.

// --- Chinese font ---
// Latin is the classic 5x7: at size n it's 7n px tall. Chinese is a
// U8g2 font that only scales by integers, so with a single 16 px one
// size 3 (21 px in Latin) stayed at 16 and titles came out small.
// With two heights, 12 and 16 px, each size takes the font x scale combination
// closest to 7n: 2 -> 16, 3 -> 12x2 = 24, 4 -> 16x2 = 32...
//
// A truly bold font (b10_b) was tried and it does NOT work at this size: the
// strokes merge and lose detail. The thin WenQuanYi ones are used and the stroke is
// compensated in printT() by repainting 1 px shifted (pseudo-bold).
// They're the same WenQuanYi as U8g2's wqy*_t_gb2312, but trimmed to the
// characters that are really painted (i18n.cpp texts and the 1025 names):
// about 80 KB instead of 500, and with the ones GB2312 didn't have (椪 from Ogerpon).
// They're regenerated with tools/make_zh_font.py when texts or names change. The
// ascent of each one is measured in applyLangFont().

void setSize(uint8_t n) {
  gReqSize = n;
  if (!gCjkFont) {
    gTextSize = n;
    gfx->setTextSize(n);
    return;
  }
  // the font and scale whose height comes closest to Latin's (7n px)
  int objetivo = 7 * n, mejorErr = 1000;
  bool chica = false;
  uint8_t escala = 1;
  for (uint8_t k = 1; k <= 4; k++) {
    for (int alto : { 16, 12 }) {  // at equal distance, the 16 one (reads better)
      if (alto == 12 && gLang == LANG_KO) continue;  // the 12 px one has no hangul
      int err = abs(alto * k - objetivo);
      if (err < mejorErr) { mejorErr = err; chica = (alto == 12); escala = k; }
    }
  }
  gfx->setFont(chica ? CJK_FONT_ZH_S : CJK_FONT_ZH);
  gFontAscent = chica ? gAsc12 : gAsc16;
  // gTextSize keeps the scale REALLY applied: setCur() multiplies the
  // ascent by it and it has to match what's painted
  gTextSize = escala;
  gfx->setTextSize(escala);
}

void setCur(int x, int y) {
  gfx->setCursor(x, y + gFontAscent * gTextSize);
}

// Sets the active language's font. It's the ONLY place that touches it: the rest of the
// code draws the same for all languages thanks to textW()/setCur().
//
// The ascent is measured instead of hard-coded: getTextBounds() returns y1 as
// the top edge's offset from the cursor, negative with the
// U8g2 fonts (which anchor at the baseline). That way setCur() can keep treating Y
// as "top" whatever the font, with no per-font magic constants.
void applyLangFont() {
  gCjkFont = LANG_IS_CJK(gLang);
  if (!gCjkFont) {
    gfx->setFont();            // classic 5x7, CP437: Y is already the top edge
    gfx->setUTF8Print(false);
    gFontAscent = 0;
    return;
  }
  gfx->setUTF8Print(true);     // CJK strings are multibyte UTF-8
  int16_t x1, y1;
  uint16_t w, h;
  gfx->setTextSize(1);
  gfx->setFont(CJK_FONT_ZH_S);
  gfx->getTextBounds("A", 0, 0, &x1, &y1, &w, &h);
  gAsc12 = -y1;                // negative y1: go up from the baseline
  gfx->setFont(CJK_FONT_ZH);
  gfx->getTextBounds("A", 0, 0, &x1, &y1, &w, &h);
  gAsc16 = -y1;
  setSize(gReqSize);           // back to the active size's font and scale
}

// ---------- text measuring (ready for CJK fonts) ----------
// Arduino_GFX's classic font advances 6 px per character at size 1, and the UI
// centred with a bare strlen(s)*6*n. That only works for one byte per character and
// fixed width: with a U8g2 font for Japanese/Korean/Chinese, neither does strlen() count
// characters (UTF-8 is multibyte) nor do they all measure the same. Centralising it here is
// what will allow adding those languages without touching every drawing point.
//
// For the classic font it returns EXACTLY the same count as before,
// so this change doesn't move a pixel in the current six languages.
uint16_t textW(const char *s, uint8_t size) {
  if (!gCjkFont) return (uint16_t)strlen(s) * 6 * size;
  // in Chinese the font depends on the size: it's measured with the `size` one and
  // the one that was set is left
  uint8_t antes = gReqSize;
  setSize(size);
  int16_t x1, y1;
  uint16_t w, h;
  gfx->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  setSize(antes);
  return w;
}

// cursor x to leave the text centred on CX
int centerX(const char *s, uint8_t size) { return CX - textW(s, size) / 2; }

// Prints respecting the active font. With CJK it repaints the text shifted
// 1 px: unifont at reduced scale leaves 1 px strokes and looks faint, and a
// truly bold font at this size merges the strokes and spoils the kana.
// Repainting thickens the stroke without deforming the glyph. Tested on the board by
// usakomint, who compared both options in Japanese.
// The nickname keyboard is alphabet only (left that way on purpose), so
// there's never CJK here and nothing needs thickening.
void printT(char c) { gfx->print(c); }

void printT(const char *s) {
  if (gCjkFont) {
    int16_t x = gfx->getCursorX(), y = gfx->getCursorY();
    gfx->print(s);
    gfx->setCursor(x + 1, y);
  }
  gfx->print(s);
}

// Screens that only change with a tap (or with data that changes very rarely):
// as long as their "key" doesn't change they aren't repainted or flushed over QSPI.
static bool staticScreen() {
  if (pet.awaitingStarter()) return true;
  if (galleryOpen || farmOpen || hubOpen || chOpen || gymsOpen || funOpen || linkOpen || friendsOpen || pgoOpen || shopOpen) return false;  // they manage their own repainting
  if (kbOpen || clockOpen) return true;
  return cardOpen && cardPage != 0;  // page 0 has the animated portrait
}
static uint32_t mixKey(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t screenKey() {
  uint32_t h = 2166136261u;
  bool starter = pet.awaitingStarter();
  h = mixKey(h, starter ? 1 + starterAskRestore * 1000 : kbOpen ? 2 : clockOpen ? 3 + statsOpen * 100 : 4 + cardPage);
  h = mixKey(h, sdEpoch);
  if (starter || clockOpen)
    h = mixKey(h, toastMsg && timeLeft(toastUntil) ? (uint32_t)(uintptr_t)toastMsg : 0);
  if (kbOpen) {
    h = mixKey(h, nameLen);
    for (int i = 0; i < nameLen; i++) h = mixKey(h, (uint8_t)nameBuf[i]);
  } else if (clockOpen) {
    h = mixKey(h, pet.lastSeenEpoch / 60);  // the time being shown
    h = mixKey(h, audioEnabled());
    h = mixKey(h, audioVolume());  // high/medium/low: without this the button didn't change until the next minute
    h = mixKey(h, userDim);
    h = mixKey(h, tempF);
    h = mixKey(h, clock12);  // 24 h / 12 h: without this it didn't change until the next minute
    h = mixKey(h, gLang);
    // el menu de la copia: sin esto solo cambiaba al cambiar el minuto
    h = mixKey(h, backupAsk);
  } else if (cardOpen) {
    for (uint32_t v : { (uint32_t)pet.speciesId, (uint32_t)pet.shiny, (uint32_t)pet.ageMinutes, (uint32_t)pet.streak,
                        (uint32_t)pet.bestStreak, (uint32_t)pet.bond, (uint32_t)pet.medals, (uint32_t)pet.weight,
                        (uint32_t)pet.trAtk, (uint32_t)pet.trDef, (uint32_t)pet.trSpe, (uint32_t)pet.geneAtk,
                        (uint32_t)pet.geneDef, (uint32_t)pet.geneSpe, (uint32_t)pet.careMistakes,
                        (uint32_t)pet.fullness, (uint32_t)pet.joy, (uint32_t)pet.energy, (uint32_t)pet.hygiene,
                        (uint32_t)pet.stepsToday, (uint32_t)gLang })
      h = mixKey(h, v);
    for (const char *c = pet.nick; *c; c++) h = mixKey(h, (uint8_t)*c);
  }
  return h;
}
