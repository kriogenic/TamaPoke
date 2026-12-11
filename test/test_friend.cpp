// Games with a friend (friendmsg.h): messages, high five and gifts.
#include "framework.h"
#include "../friendmsg.h"
#include "../linkproto.h"

TEST(friend, los_mensajes_caben_y_van_y_vuelven) {
  CHECK(F_ATH_LEN <= LINK_BODY_MAX && F_RACE_LEN <= LINK_BODY_MAX && F_ROUND_LEN <= LINK_BODY_MAX);
  uint8_t b[LINK_BODY_MAX];
  FAthlete a;
  a.dex = 1025; a.gA = 91; a.gD = 110; a.gS = 99; a.tA = 7; a.tD = 100; a.tS = 0; a.mega = 1; a.shiny = 1;
  CHECK_EQ(fPutAth(b, a), (size_t)F_ATH_LEN);
  FAthlete c;
  CHECK(fGetAth(b, F_ATH_LEN, c));
  CHECK_EQ(c.dex, (int16_t)1025);
  CHECK(c.gA == 91 && c.gD == 110 && c.gS == 99 && c.tA == 7 && c.tD == 100 && c.tS == 0 && c.mega && c.shiny);
  CHECK(!fGetAth(b, F_ATH_LEN - 1, c));

  FInvite v;
  v.kind = FK_GYM; v.a = 3; v.b = 8;
  CHECK_EQ(fPutInvite(b, v), (size_t)F_INVITE_LEN);
  FInvite w;
  CHECK(fGetInvite(b, F_INVITE_LEN, w));
  CHECK(w.kind == FK_GYM && w.a == 3 && w.b == 8);
  b[0] = 9;  // unknown type
  CHECK(!fGetInvite(b, F_INVITE_LEN, w));

  FInviteAns ans;
  ans.kind = FK_RACE; ans.answer = FW_OK; ans.ath = a;
  CHECK_EQ(fPutInviteAns(b, ans), (size_t)F_INVITE_ANS_LEN);
  FInviteAns ans2;
  CHECK(fGetInviteAns(b, F_INVITE_ANS_LEN, ans2));
  CHECK(ans2.kind == FK_RACE && ans2.answer == FW_OK && ans2.ath.dex == 1025);
}

TEST(friend, la_carrera_llega_igual) {
  uint8_t b[LINK_BODY_MAX];
  FRace r;
  r.ev = 4;
  r.dex[0] = 4; r.dex[1] = 1; r.dex[2] = 999;
  r.shiny[1] = 1;
  r.marks[0] = 1.85f; r.marks[1] = 1.4f; r.marks[2] = 2.05f;
  CHECK_EQ(fPutRace(b, r), (size_t)F_RACE_LEN);
  FRace s;
  CHECK(fGetRace(b, F_RACE_LEN, s));
  CHECK_EQ(s.ev, (uint8_t)4);
  for (int i = 0; i < 3; i++) {
    CHECK_EQ(s.dex[i], r.dex[i]);
    CHECK_EQ(s.shiny[i], r.shiny[i]);
    CHECK(s.marks[i] == r.marks[i]);  // the same bits: both screens see the same mark
  }
}

TEST(friend, la_prueba_del_gimnasio_llega_igual) {
  uint8_t b[LINK_BODY_MAX];
  FRound r;
  r.round = 2; r.ev = 9; r.wins = 1; r.lost = 1; r.league = 1; r.member = 4; r.region = 8; r.gym = 8;
  r.mineDex = 25; r.foeDex = 1007; r.mineShiny = 1; r.mineHelper = 1;
  r.marks[0] = 612.5f; r.marks[1] = 600.25f;
  CHECK_EQ(fPutRound(b, r), (size_t)F_ROUND_LEN);
  FRound s;
  CHECK(fGetRound(b, F_ROUND_LEN, s));
  CHECK(s.round == 2 && s.ev == 9 && s.wins == 1 && s.lost == 1 && s.league == 1 && s.member == 4);
  CHECK(s.region == 8 && s.gym == 8 && s.mineDex == 25 && s.foeDex == 1007 && s.mineShiny == 1 && s.mineHelper == 1);
  CHECK(s.marks[0] == 612.5f && s.marks[1] == 600.25f);
  CHECK(!fGetRound(b, F_ROUND_LEN - 1, s));
  FGymEnd e, f;
  e.won = 1; e.region = 2; e.gym = 7; e.member = 0;
  CHECK_EQ(fPutGymEnd(b, e), (size_t)F_GYM_END_LEN);
  CHECK(fGetGymEnd(b, F_GYM_END_LEN, f));
  CHECK(f.won == 1 && f.region == 2 && f.gym == 7);
}

TEST(friend, chocar_los_cinco_a_la_vez) {
  HiFive h;
  CHECK(!h.tapMine(1000));
  CHECK(h.tapTheirs(1600));   // 600 ms later: high five
  CHECK(!h.tapTheirs(1700));  // that pair was already used
  CHECK(!h.tapMine(5000));
  CHECK(!h.tapTheirs(6200));  // 1.2 s: too late
  CHECK(h.tapMine(6500));     // but with a new tap of mine, yes
  HiFive k;
  CHECK(!k.tapTheirs(100));
  CHECK(k.tapMine(1099));     // in the other order
  HiFive w;
  CHECK(!w.tapMine(0xFFFFFF00u));
  CHECK(w.tapTheirs(0x00000100u));  // millis() wraps around between the two
}

TEST(friend, regalos_sin_duplicar_ni_perder) {
  uint8_t b[8];
  uint32_t tx;
  uint8_t it;
  CHECK_EQ(fPutGift(b, 0xCAFE0001u, 6), (size_t)5);
  CHECK(fGetGift(b, 5, tx, it));
  CHECK(tx == 0xCAFE0001u && it == 6);
  GiftOut o;
  o.start(77, 3, 1000);
  CHECK(!o.answer(78));         // another transaction: not ours
  CHECK(!o.expired(1000 + FRIEND_ASK_MS - 1));
  CHECK(o.answer(77));
  CHECK(!o.on);
  CHECK(!o.answer(77));         // a repeated answer doesn't count twice
  o.start(80, 3, 0);
  CHECK(o.expired(FRIEND_ASK_MS));  // no answer: it's returned
  GiftSeen s;
  CHECK(!s.seen(5));
  s.add(5);
  CHECK(s.seen(5));
  for (uint32_t t = 100; t < 100 + GIFT_SEEN; t++) s.add(t);
  CHECK(!s.seen(5));  // the oldest ones drop out
  CHECK(s.seen(100 + GIFT_SEEN - 1));
}

#include "../pet.h"

TEST(friend, lo_criado_por_un_amigo_es_solo_una_marca) {
  Pet p;
  p.begin();
  uint8_t bits[PET_DEX_BYTES] = {};
  bits[0] = 0x01;                  // #1
  bits[PET_DEX_BYTES - 1] = 0xFF;  // includes bits beyond 1025: they don't count
  uint8_t antes = p.unlockedRegions();
  p.addFriendDex(bits, sizeof(bits));
  CHECK(p.isFriendSeen(1));
  CHECK(p.isFriendSeen(1025));
  CHECK(!p.isFriendSeen(2));
  CHECK(!p.isFriendSeen(1026));
  CHECK(!p.isRegistered(1025));            // not raised
  CHECK_EQ(p.unlockedRegions(), antes);    // nor does it open regions
}

// ---------- trade (Trade): two fake boards and a link that loses or repeats ----------
#include <set>
#include <vector>
#include <functional>

struct FakeBoard : TradeIO {
  std::set<int16_t> farm;
  std::vector<std::pair<uint8_t, std::vector<uint8_t>>> out;
  uint8_t can = FT_OK;
  bool sdOk = true;
  int stores = 0, removes = 0;
  std::vector<uint8_t> ev;  // the TE_* that reach the screen
  Trade tr;
  bool send(uint8_t type, const uint8_t *b, uint16_t n) override {
    out.push_back({ type, std::vector<uint8_t>(b, b + n) });
    return true;
  }
  bool farmHas(int16_t d) override { return farm.count(d) > 0; }
  uint8_t canTrade() override { return can; }
  bool store(const uint8_t *rec, uint8_t len) override {
    if (!sdOk || len < 2) return false;
    int16_t d;
    memcpy(&d, rec, 2);
    farm.insert(d);
    stores++;
    return true;
  }
  bool remove(int16_t d) override {
    removes++;
    return farm.erase(d) > 0;
  }
};

// the "card": the species in front and some padding
static std::vector<uint8_t> fakeRec(int16_t d) {
  std::vector<uint8_t> r(64, 0x5A);
  memcpy(r.data(), &d, 2);
  return r;
}

typedef std::function<bool(uint8_t type)> Drop;  // true: that message is lost

// what from sent, to to (once or twice); empties from's outbox
static void deliver(FakeBoard &from, FakeBoard &to, uint32_t now, Drop drop = nullptr, bool twice = false) {
  auto msgs = from.out;
  from.out.clear();
  for (auto &m : msgs) {
    for (int k = 0; k < (twice ? 2 : 1); k++) {
      if (drop && drop(m.first)) continue;
      uint8_t e = to.tr.rx(to, m.first, m.second.data(), (uint16_t)m.second.size(), now);
      if (e != TE_NONE) to.ev.push_back(e);
    }
  }
}

// each pass: both loops and the messages in both directions, for ms
static uint32_t run(FakeBoard &a, FakeBoard &b, uint32_t now, uint32_t ms, Drop dropAB = nullptr, Drop dropBA = nullptr,
                    bool twice = false) {
  for (uint32_t t = 0; t <= ms; t += 100, now += 100) {
    uint8_t e = a.tr.loop(a, now);
    if (e != TE_NONE) a.ev.push_back(e);
    e = b.tr.loop(b, now);
    if (e != TE_NONE) b.ev.push_back(e);
    deliver(a, b, now, dropAB, twice);
    deliver(b, a, now, dropBA, twice);
  }
  return now;
}

static bool hasEv(const FakeBoard &f, uint8_t e) {
  for (uint8_t x : f.ev)
    if (x == e) return true;
  return false;
}

// A offers da (txid 77), B answers with db: both see the pair
static uint32_t pairUp(FakeBoard &a, FakeBoard &b, int16_t da, int16_t db, uint32_t now = 1000) {
  auto ra = fakeRec(da), rb = fakeRec(db);
  CHECK(a.tr.offer(a, 77, da, ra.data(), (uint8_t)ra.size(), now));
  deliver(a, b, now);
  CHECK(hasEv(b, TE_OFFER_IN));
  CHECK(b.tr.pick(b, db, rb.data(), (uint8_t)rb.size(), now + 2000));
  deliver(b, a, now + 2000);
  CHECK(hasEv(a, TE_PAIR));
  return now + 2000;
}

TEST(trade, el_intercambio_normal_cambia_uno_por_otro) {
  FakeBoard a, b;
  a.farm = { 1, 4 };
  b.farm = { 7 };
  uint32_t now = pairUp(a, b, 4, 7);
  CHECK(a.tr.confirm(a, now));
  CHECK(b.tr.confirm(b, now + 500));
  run(a, b, now + 500, 3000);
  CHECK(a.farm == std::set<int16_t>({ 1, 7 }));
  CHECK(b.farm == std::set<int16_t>({ 4 }));
  CHECK_EQ(a.stores, 1);
  CHECK_EQ(b.stores, 1);
  CHECK_EQ(a.removes, 1);
  CHECK_EQ(b.removes, 1);
  CHECK(hasEv(a, TE_DONE) && hasEv(b, TE_DONE));
  CHECK(!a.tr.active() && !b.tr.active());
}

TEST(trade, mi_si_perdido_se_repite) {
  FakeBoard a, b;
  a.farm = { 4 };
  b.farm = { 7 };
  uint32_t now = pairUp(a, b, 4, 7);
  b.tr.confirm(b, now);
  a.tr.confirm(a, now);
  int perdidos = 0;
  run(a, b, now, 5000, [&](uint8_t t) { return t == FM_TRADE_OK && perdidos++ < 2; });  // A's first 2 yeses
  CHECK(a.farm == std::set<int16_t>({ 7 }));
  CHECK(b.farm == std::set<int16_t>({ 4 }));
}

TEST(trade, sin_su_done_quedan_dos_copias_nunca_ninguna) {
  FakeBoard a, b;
  a.farm = { 1, 4 };
  b.farm = { 7 };
  uint32_t now = pairUp(a, b, 4, 7);
  a.tr.confirm(a, now);
  b.tr.confirm(b, now);
  // every DONE from B to A is lost: A saves the 7 but doesn't remove its 4
  run(a, b, now, FRIEND_TRADE_COMMIT_MS + 3000, nullptr, [](uint8_t t) { return t == FM_TRADE_DONE; });
  CHECK(a.farm == std::set<int16_t>({ 1, 4, 7 }));
  CHECK(b.farm == std::set<int16_t>({ 4 }));
  CHECK_EQ(a.removes, 0);
  CHECK(hasEv(a, TE_DONE));
  CHECK(!a.tr.active());
}

TEST(trade, los_mensajes_repetidos_no_guardan_ni_quitan_dos_veces) {
  FakeBoard a, b;
  a.farm = { 4 };
  b.farm = { 7 };
  uint32_t now = pairUp(a, b, 4, 7);
  a.tr.confirm(a, now);
  b.tr.confirm(b, now);
  run(a, b, now, 4000, nullptr, nullptr, true);
  CHECK(a.farm == std::set<int16_t>({ 7 }));
  CHECK(b.farm == std::set<int16_t>({ 4 }));
  CHECK_EQ(a.stores + b.stores, 2);
  CHECK_EQ(a.removes + b.removes, 2);
  // a yes arriving late, already finished: answers DONE again and touches nothing
  uint8_t ok[8];
  linkPut32(ok, 77);
  linkPut16(ok + 4, 7);
  linkPut16(ok + 6, 4);
  a.out.clear();
  a.tr.rx(a, FM_TRADE_OK, ok, sizeof(ok), now + 5000);
  CHECK(!a.out.empty() && a.out.back().first == FM_TRADE_DONE);
  CHECK_EQ(a.stores, 1);
}

TEST(trade, decir_que_no_antes_no_cambia_nada) {
  FakeBoard a, b;
  a.farm = { 4 };
  b.farm = { 7 };
  auto ra = fakeRec(4);
  a.tr.offer(a, 77, 4, ra.data(), (uint8_t)ra.size(), 0);
  deliver(a, b, 0);
  b.tr.cancel(b, FT_NO);  // "no" to the question
  deliver(b, a, 10);
  CHECK(hasEv(a, TE_NO));
  CHECK_EQ((int)a.tr.why, (int)FT_NO);
  // and after seeing the pair, one says no
  FakeBoard c, d;
  c.farm = { 4 };
  d.farm = { 7 };
  uint32_t now = pairUp(c, d, 4, 7);
  c.tr.confirm(c, now);
  d.tr.cancel(d, FT_NO);
  run(c, d, now, 3000);
  CHECK(c.farm == std::set<int16_t>({ 4 }) && d.farm == std::set<int16_t>({ 7 }));
  CHECK(hasEv(c, TE_NO));
  CHECK(!c.tr.active() && !d.tr.active());
}

TEST(trade, si_el_otro_no_dice_si_se_acaba_sin_cambios) {
  FakeBoard a, b;
  a.farm = { 4 };
  b.farm = { 7 };
  uint32_t now = pairUp(a, b, 4, 7);
  a.tr.confirm(a, now);
  run(a, b, now, FRIEND_TRADE_MS + 2000);  // B never says yes
  CHECK(a.farm == std::set<int16_t>({ 4 }) && b.farm == std::set<int16_t>({ 7 }));
  CHECK(hasEv(a, TE_FAIL));
  CHECK(!a.tr.active() && !b.tr.active());
  CHECK_EQ(a.stores + b.stores + a.removes + b.removes, 0);
}

TEST(trade, reiniciar_a_medias_no_pierde_ninguno) {
  // B saves A's and reboots before removing its own
  FakeBoard a, b;
  a.farm = { 4 };
  b.farm = { 7 };
  uint32_t now = pairUp(a, b, 4, 7);
  a.tr.confirm(a, now);
  b.tr.confirm(b, now);
  deliver(a, b, now);  // A's yes arrives: B saves the 4 and says DONE
  CHECK(b.farm.count(4) && b.farm.count(7));
  b.tr = Trade();  // reboot: RAM zeroed (the farm stays)
  run(a, b, now, FRIEND_TRADE_COMMIT_MS + FRIEND_TRADE_MS + 2000);
  // both 4 and 7 still exist on some farm
  CHECK((a.farm.count(4) || b.farm.count(4)) && (a.farm.count(7) || b.farm.count(7)));
  CHECK(!a.tr.active());
  // A reboots with its yes given, before saving: nothing changes in A
  FakeBoard c, d;
  c.farm = { 4 };
  d.farm = { 7 };
  now = pairUp(c, d, 4, 7);
  c.tr.confirm(c, now);
  c.tr = Trade();
  d.tr.confirm(d, now);
  run(c, d, now, FRIEND_TRADE_MS + FRIEND_TRADE_COMMIT_MS + 2000);
  CHECK((c.farm.count(4) || d.farm.count(4)) && (c.farm.count(7) || d.farm.count(7)));
  CHECK(c.farm.count(4) == 1);
}

// B ya tiene el que ofrece A: el "no" sale sin preguntar si B esta libre (eso deja lo que B hacia con A)
struct CountingBoard : FakeBoard {
  int asked = 0;
  uint8_t canTrade() override {
    asked++;
    return FakeBoard::canTrade();
  }
};

TEST(trade, ya_lo_tengo_no_deja_lo_que_se_hacia) {
  FakeBoard a;
  CountingBoard b;
  a.farm = { 4 };
  b.farm = { 4, 7 };
  b.can = FT_BUSY;
  auto ra = fakeRec(4);
  a.tr.offer(a, 77, 4, ra.data(), (uint8_t)ra.size(), 0);
  deliver(a, b, 0);
  CHECK_EQ(b.asked, 0);
  deliver(b, a, 10);
  CHECK(hasEv(a, TE_NO));
  CHECK_EQ((int)a.tr.why, (int)FT_HAVE);
  // sin tenerlo, si se pregunta
  FakeBoard c;
  CountingBoard d;
  c.farm = { 4 };
  d.farm = { 7 };
  d.can = FT_BUSY;
  auto rc = fakeRec(4);
  c.tr.offer(c, 78, 4, rc.data(), (uint8_t)rc.size(), 0);
  deliver(c, d, 0);
  CHECK_EQ(d.asked, 1);
  deliver(d, c, 10);
  CHECK_EQ((int)c.tr.why, (int)FT_BUSY);
}

TEST(trade, uno_por_especie_y_nunca_el_mismo) {
  // B already has the one A offers: no
  FakeBoard a, b;
  a.farm = { 4 };
  b.farm = { 4, 7 };
  auto ra = fakeRec(4);
  a.tr.offer(a, 77, 4, ra.data(), (uint8_t)ra.size(), 0);
  deliver(a, b, 0);
  CHECK(!hasEv(b, TE_OFFER_IN));
  deliver(b, a, 10);
  CHECK(hasEv(a, TE_NO));
  CHECK_EQ((int)a.tr.why, (int)FT_HAVE);
  // you can't answer with the same species
  FakeBoard c, d;
  c.farm = { 4 };
  d.farm = { 4 + 0, 9 };
  d.farm.erase(4);
  d.farm.insert(5);
  auto rc = fakeRec(4);
  c.tr.offer(c, 78, 4, rc.data(), (uint8_t)rc.size(), 0);
  deliver(c, d, 0);
  auto r4 = fakeRec(4);
  CHECK(!d.tr.pick(d, 4, r4.data(), (uint8_t)r4.size(), 10));
  // A already has the one B chooses: B chooses again (and that one stays marked)
  FakeBoard e, f;
  e.farm = { 4, 7 };
  f.farm = { 7, 9 };
  auto re = fakeRec(4), r7 = fakeRec(7), r9 = fakeRec(9);
  e.tr.offer(e, 79, 4, re.data(), (uint8_t)re.size(), 0);
  deliver(e, f, 0);
  CHECK(f.tr.pick(f, 7, r7.data(), (uint8_t)r7.size(), 10));
  deliver(f, e, 10);
  CHECK(!hasEv(e, TE_PAIR));
  deliver(e, f, 20);
  CHECK(hasEv(f, TE_REPICK));
  CHECK(f.tr.isBlocked(7) && f.tr.isBlocked(4));
  CHECK(!f.tr.pick(f, 7, r7.data(), (uint8_t)r7.size(), 30));
  CHECK(f.tr.pick(f, 9, r9.data(), (uint8_t)r9.size(), 30));
  deliver(f, e, 30);
  CHECK(hasEv(e, TE_PAIR));
  e.tr.confirm(e, 40);
  f.tr.confirm(f, 40);
  run(e, f, 40, 3000);
  CHECK(e.farm == std::set<int16_t>({ 7, 9 }));
  CHECK(f.farm == std::set<int16_t>({ 4, 7 }));
}

TEST(trade, si_la_sd_falla_al_guardar_no_se_quita_nada) {
  FakeBoard a, b;
  a.farm = { 4 };
  b.farm = { 7 };
  b.sdOk = false;
  uint32_t now = pairUp(a, b, 4, 7);
  a.tr.confirm(a, now);
  b.tr.confirm(b, now);
  run(a, b, now, FRIEND_TRADE_COMMIT_MS + 2000);
  CHECK(b.farm == std::set<int16_t>({ 7 }));
  CHECK((a.farm.count(4) || b.farm.count(4)) && (a.farm.count(7) || b.farm.count(7)));
  CHECK(a.farm.count(4) == 1);  // A didn't remove its 4: B never said DONE
  CHECK(hasEv(b, TE_FAIL));
}

TEST(trade, los_dos_ofrecen_a_la_vez) {
  FakeBoard a, b;
  a.farm = { 4 };
  b.farm = { 7 };
  auto ra = fakeRec(4), rb = fakeRec(7);
  a.tr.offer(a, 50, 4, ra.data(), (uint8_t)ra.size(), 0);
  b.tr.offer(b, 60, 7, rb.data(), (uint8_t)rb.size(), 0);
  deliver(a, b, 10);  // A's arrives at B (lower txid): it switches to answering
  deliver(b, a, 10);  // B's arrives at A: busy
  CHECK(hasEv(b, TE_OFFER_IN));
  CHECK_EQ((int)a.tr.st, (int)TR_ASKED);
  CHECK_EQ((int)b.tr.st, (int)TR_PICK);
  // el que cede ya tiene el del otro: dice que no, y su pantalla se entera (no queda colgada)
  FakeBoard c, d;
  c.farm = { 4 };
  d.farm = { 7, 4 };
  auto rc = fakeRec(4), rd = fakeRec(7);
  c.tr.offer(c, 50, 4, rc.data(), (uint8_t)rc.size(), 0);
  d.tr.offer(d, 60, 7, rd.data(), (uint8_t)rd.size(), 0);
  deliver(c, d, 10);
  deliver(d, c, 10);
  CHECK(hasEv(d, TE_NO));
  CHECK(!d.tr.active());
  CHECK(hasEv(c, TE_NO));
  CHECK_EQ((int)c.tr.why, (int)FT_HAVE);
  CHECK(!c.tr.active());
}

TEST(trade, el_mensaje_va_y_vuelve) {
  uint8_t b[F_TRADE_HDR + F_TRADE_REC_MAX];
  auto r = fakeRec(1025);
  size_t n = fPutTrade(b, 0xA1B2C3D4, 1, 1025, r.data(), (uint8_t)r.size());
  CHECK_EQ(n, (size_t)(F_TRADE_HDR + 64));
  CHECK(n <= LINK_BODY_MAX);
  uint32_t tx;
  uint8_t ans, len;
  int16_t dex;
  const uint8_t *rec;
  CHECK(fGetTrade(b, n, tx, ans, dex, rec, len));
  CHECK(tx == 0xA1B2C3D4 && ans == 1 && dex == 1025 && len == 64 && memcmp(rec, r.data(), 64) == 0);
  CHECK(!fGetTrade(b, F_TRADE_HDR, tx, ans, dex, rec, len));                       // no card
  CHECK(!fGetTrade(b, F_TRADE_HDR + F_TRADE_REC_MAX + 1, tx, ans, dex, rec, len));  // too much
  b[4] = 2;
  CHECK(!fGetTrade(b, n, tx, ans, dex, rec, len));  // neither starting nor answering
}
