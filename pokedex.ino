// Pokedex gallery: a cover per region (landscape and name) and, on tapping it, its pokemon.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

// ---------- pokedex gallery ----------

#define GAL_X 73
#define GAL_Y 84
#define GAL_CELL 80

// "a friend raised it" mark ("见面"): a little pink heart in the corner of the cell
void drawFriendMark(int cx, int cy) {
  const uint16_t c = C565(0xf0, 0x70, 0x98);
  gfx->fillCircle(cx - 4, cy - 2, 5, c);
  gfx->fillCircle(cx + 4, cy - 2, 5, c);
  gfx->fillTriangle(cx - 9, cy, cx + 9, cy, cx, cy + 10, c);
}

// draws a thumbnail centred in its cell; sil=true paints it in ink
void drawThumb(const uint8_t *b, int x, int y, int s, bool sil) { drawThumbIn(b, x, y, s, sil, GAL_CELL); }

// centred in a cell of `cell` px
void drawThumbIn(const uint8_t *b, int x, int y, int s, bool sil, int cell) {
  uint8_t w = b[0], h = b[1], n = b[2];
  const uint8_t *pal = b + 3;
  const uint8_t *d = pal + n * 2;
  int ox = x + (cell - w * s) / 2;
  int oy = y + (cell - h * s) / 2;
  for (int r = 0; r < h; r++) {
    const uint8_t *row = d + r * w;
    forRuns(w, [&](int c) { return indexedKey(row[c], sil); },
            [&](int c0, int len, int k) {
              uint16_t col = sil ? INK_K : (uint16_t)(pal[k * 2] | (pal[k * 2 + 1] << 8));
              gfx->fillRect(ox + c0 * s, oy + r * s, len * s, s, col);
            });
  }
}

void renderGallery() {
  if (galleryDetail) {  // detail view: always redrawn (animated)
    gfx->fillScreen(RGB565_BLACK);
    gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
    const DexEntry &d = DEX_TBL[galleryDetail];
    bool reg = galleryShowAll || pet.isRegistered(galleryDetail);
    char head[32];
    snprintf(head, sizeof(head), "N.%03d %s%s", galleryDetail,
             pet.isShinyRegistered(galleryDetail) ? "*" : "", reg ? dexName(galleryDetail) : "???");
    gfx->setTextColor(reg ? d.accent : UI_INK);
    // auto-shrinks long names (they don't fit at t3), measuring instead of counting
    // bytes; 13 characters at size 3 are the 234 px from before.
    setSize(3);
    int gts = (textW(head, 3) <= 234) ? 3 : 2;
    setSize(gts);
    setCur(centerX(head, gts), gts == 3 ? 56 : 60);
    printT(head);
    if (galleryPmd.loaded) {
      // animated and in colour if registered; static silhouette if not ("?" style)
      drawPmdActM(galleryPmd, PMD_IDLE, CX, 300, reg ? millis() : 0, true, !reg, 6);
    } else {
      const uint8_t *t = thumbs.get(galleryDetail);
      if (t) drawThumb(t, CX - GAL_CELL, 135, 4, !reg);
    }
    if (reg) {  // its type, its species stats and which tournament events it shines in
      uint8_t ty = typeOf(galleryDetail);
      gfx->setTextColor(TYPE_COL[ty]);
      setSize(2);
      setCur(centerX(T((StrId)(S_TY_NORMAL + ty)), 2), 96);
      printT(T((StrId)(S_TY_NORMAL + ty)));
      char l[64];
      snprintf(l, sizeof(l), T(S_BASE_FMT), d.bHp, d.bAtk, d.bDef, d.bSpe);
      gfx->setTextColor(UI_INK);
      setCur(centerX(l, 2), 316);
      printT(l);
      Athlete a = athleteOf(galleryDetail);
      uint8_t e1 = 0, e2 = 1;  // the two best
      for (uint8_t e = 0; e < EV_COUNT; e++) {
        float r = athleteRating(a, e);
        if (r > athleteRating(a, e1)) { e2 = e1; e1 = e; }
        else if (e != e1 && r > athleteRating(a, e2)) e2 = e;
      }
      if (e2 == e1) e2 = e1 ? 0 : 1;
      snprintf(l, sizeof(l), T(S_GOOD_AT_FMT), T(EV_NAME[e1]), T(EV_NAME[e2]));
      setCur(centerX(l, 2), 344);
      printT(l);
    }
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_DETAIL_BACK), 2), 396);
    printT(T(S_DETAIL_BACK));
    gfx->flush();
    return;
  }

  if (!galleryDirty) return;  // the grid is static
  galleryDirty = false;

  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  drawRegionDots();
  if (!galleryGrid) {
    renderRegionCover();
    gfx->flush();
    return;
  }
  const Region &rg = REGIONS[galleryRegion];
  char head[40];
  snprintf(head, sizeof(head), "%s %u/%d", T((StrId)(S_REGION_1 + galleryRegion)),
           regionRegistered(galleryRegion), rg.last - rg.first + 1);
  gfx->setTextColor(UI_INK);
  setSize(3);
  int hs = (textW(head, 3) <= 300) ? 3 : 2;
  setSize(hs);
  setCur(centerX(head, hs), 36);
  printT(head);

  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      int16_t dex = rg.first + galleryPage * 16 + r * 4 + c;
      if (dex > rg.last) break;
      int x = GAL_X + c * GAL_CELL, y = GAL_Y + r * GAL_CELL;
      const uint8_t *t = thumbs.get(dex);
      if (t) {
        drawThumb(t, x, y, 2, !galleryShowAll && !pet.isRegistered(dex));
        if (!galleryShowAll && !pet.isRegistered(dex) && pet.isFriendSeen(dex)) drawFriendMark(x + 64, y + 12);
        if (pet.isShinyRegistered(dex)) {
          gfx->setTextColor(UI_BAR_WARN);
          setSize(2);
          setCur(x + 62, y + 4);
          printT("*");
        }
      } else {
        char num[6];
        snprintf(num, sizeof(num), "%d", dex);
        gfx->setTextColor(UI_HINT);
        setSize(2);
        setCur(x + 24, y + 32);
        printT(num);
      }
    }
  }
  if (pet.regionDone & (1 << galleryRegion)) drawCrown(CX + textW(head, hs) / 2 + 16, 30);
  // page inside the region (up/down), with arrows if there are more
  char pg[8];
  snprintf(pg, sizeof(pg), "%d/%d", galleryPage + 1, regionPages(galleryRegion));
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(pg, 2), 410);
  printT(pg);
  int w = textW(pg, 2);
  if (galleryPage > 0) gfx->fillTriangle(CX - w / 2 - 28, 424, CX - w / 2 - 20, 410, CX - w / 2 - 12, 424, UI_INK);
  if (galleryPage < regionPages(galleryRegion) - 1)
    gfx->fillTriangle(CX + w / 2 + 12, 410, CX + w / 2 + 28, 410, CX + w / 2 + 20, 424, UI_INK);
  gfx->flush();
}

// nine dots at the bottom: which region you're in (filled), the open ones in ink,
// the closed ones in grey
void drawRegionDots() {
  uint8_t abiertas = pet.unlockedRegions();
  for (int r = 0; r < REGION_COUNT; r++) {
    int x = CX - (REGION_COUNT - 1) * 8 + r * 16;
    uint16_t c = r < abiertas ? UI_INK : UI_TRACK;
    if (r == galleryRegion) gfx->fillCircle(x, 444, 5, c);
    else gfx->drawCircle(x, 444, 4, c);
  }
}

// the egg ones (common and rare) of a region: how many there are and how many registered
static void regionHatchCount(int r, unsigned &got, unsigned &total) {
  got = total = 0;
  if (pet.easyRegions) {  // easy regions: a few of any rarity
    for (int d = REGIONS[r].first; d <= REGIONS[r].last; d++)
      if (pet.isRegistered(d)) got++;
    total = EASY_REGION_REG;
    if (got > total) got = total;
    return;
  }
  for (int d = REGIONS[r].first; d <= REGIONS[r].last; d++) {
    uint8_t ra = DEX_TBL[d].rarity;
    if (ra != R_COMUN && ra != R_RARO) continue;
    total++;
    if (pet.isRegistered(d)) got++;
  }
}

static void drawLock(int x, int y) {  // padlock
  gfx->fillRoundRect(x - 12, y - 22, 24, 26, 12, UI_INK);
  gfx->fillRoundRect(x - 7, y - 17, 14, 22, 7, UI_BG_DAY);
  gfx->fillRoundRect(x - 18, y, 36, 28, 6, UI_INK);
  gfx->fillCircle(x, y + 12, 4, UI_BG_DAY);
  gfx->fillRect(x - 1, y + 14, 3, 7, UI_BG_DAY);
}

// dimmed landscape (closed region): at half and somewhat grey
static uint16_t dimRegionPx(uint16_t v) {
  return (uint16_t)((((v >> 11) & 31) / 2 + 6) << 11 | (((v >> 5) & 63) / 2 + 12) << 5 | ((v & 31) / 2 + 6));
}

// cover of a region (one page per region): its big landscape and its name.
// Open: how many are registered and "tap to see"; closed: dimmed, with a
// padlock and what's missing from the previous one; complete: crown
#define COVER_W 418  // landscape at x3.6, centred on the screen: the biggest
#define COVER_H 166  // that fits whole in the circle (209^2 + 83^2 < 231^2)
#define COVER_Y (CY - COVER_H / 2)
void renderRegionCover() {
  bool abierta = galleryShowAll || galleryRegion < pet.unlockedRegions();
  const char *nm = T((StrId)(S_REGION_1 + galleryRegion));
  gfx->setTextColor(abierta ? UI_INK : UI_HINT);
  setSize(4);
  setCur(centerX(nm, 4), 96);
  printT(nm);
  if (pet.regionDone & (1 << galleryRegion)) drawCrown(CX + textW(nm, 4) / 2 + 18, 100);
  // nearest-neighbour scaling: each source row is computed once
  const uint16_t *img = REGION_IMG[galleryRegion];
  uint16_t fila[COVER_W];
  int sy = -1;
  for (int y = 0; y < COVER_H; y++) {
    int ny = y * REGION_IMG_H / COVER_H;
    if (ny != sy) {
      sy = ny;
      for (int x = 0; x < COVER_W; x++) {
        uint16_t v = img[sy * REGION_IMG_W + x * REGION_IMG_W / COVER_W];
        fila[x] = abierta ? v : dimRegionPx(v);
      }
    }
    gfx->draw16bitRGBBitmap(CX - COVER_W / 2, COVER_Y + y, fila, COVER_W, 1);
  }
  int bajo = COVER_Y + COVER_H;  // 316
  if (abierta) {
    const Region &rg = REGIONS[galleryRegion];
    char cnt[16];
    snprintf(cnt, sizeof(cnt), "%u/%d", regionRegistered(galleryRegion), rg.last - rg.first + 1);
    gfx->setTextColor(UI_INK);
    setSize(3);
    setCur(centerX(cnt, 3), bajo + 18);
    printT(cnt);
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_TAP_OPEN), 2), bajo + 64);
    printT(T(S_TAP_OPEN));
    return;
  }
  drawLock(CX, CY - 3);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_REGION_LOCKED), 3), bajo + 14);
  printT(T(S_REGION_LOCKED));
  const char *pista = T(pet.easyRegions ? S_UNLOCK_EASY_HINT : S_UNLOCK_HINT);
  setSize(2);
  int ps = textW(pista, 2) <= 330 ? 2 : 1;  // further down the circle narrows
  setSize(ps);
  setCur(centerX(pista, ps), bajo + 50);
  printT(pista);
  unsigned got, total;
  regionHatchCount(galleryRegion - 1, got, total);
  char l[48];
  snprintf(l, sizeof(l), "%s %u/%u", T((StrId)(S_REGION_1 + galleryRegion - 1)), got, total);
  gfx->setTextColor(got < total ? UI_BAR_BAD : UI_BAR_OK);
  setSize(2);
  setCur(centerX(l, 2), bajo + 78);
  printT(l);
}

// ---------- pokedex by regions ----------

int regionPages(int r) { return (REGIONS[r].last - REGIONS[r].first + 1 + 15) / 16; }

unsigned regionRegistered(int r) {
  unsigned n = 0;
  for (int d = REGIONS[r].first; d <= REGIONS[r].last; d++)
    if (pet.isRegistered(d)) n++;
  return n;
}

void galleryTap(int16_t x, int16_t y) {
  if (galleryDetail) {  // back to the grid
    galleryDetail = 0;
    galleryPmd.unload();
    galleryDirty = true;
    return;
  }
  if (!galleryGrid) {  // region cover
    if (y < 72) {       // header = leave the pokedex
      galleryOpen = false;
      return;
    }
    if (!galleryShowAll && galleryRegion >= pet.unlockedRegions()) return;  // closed
    galleryGrid = true;  // tap = see its pokemon
    galleryPage = 0;
    galleryDirty = true;
    return;
  }
  if (y < 72) {  // grid header = back to the cover
    galleryGrid = false;
    galleryDirty = true;
    return;
  }
  // same reason as in the keyboard: filter before dividing
  if (x < GAL_X || y < GAL_Y) return;
  int c = (x - GAL_X) / GAL_CELL, r = (y - GAL_Y) / GAL_CELL;
  if (c > 3 || r > 3) return;
  int16_t dex = REGIONS[galleryRegion].first + galleryPage * 16 + r * 4 + c;
  if (dex > REGIONS[galleryRegion].last) return;
  galleryDetail = dex;
  galleryPmd.load(dex, pet.isShinyRegistered(dex));
}
