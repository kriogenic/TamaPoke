// Tests of the pet logic (pet.cpp) over the host shims.
#include "framework.h"
#include "shim/Arduino.h"
#include "../pet.h"
#include "../dex.h"
#include "../regions.h"
#include "../fun.h"
#include "../pgp_proto.h"
#include <string.h>
#include <set>

// ---------------------------------------------------------------- helpers
static void advance(Pet &p, uint32_t minutes) {
  for (uint32_t i = 0; i < minutes; i++) {
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
  }
}

// freshly hatched pet of the requested species, with a clean NVS
static void makePet(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  p.eggTap();
  p.eggTap();
  p.eggTap();  // 3 taps = immediate hatching
  p.nature = NAT_EASY;  // the personality is drawn: here without quirks, to measure the base
}

static void setStats(Pet &p, uint8_t f, uint8_t j, uint8_t e, uint8_t h) {
  p.fullness = f; p.joy = j; p.energy = e; p.hygiene = h;
}

// ---------------------------------------------------------------- egg
TEST(egg, primera_partida_pide_inicial) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.isEgg());
  CHECK(p.awaitingStarter());
  CHECK_EQ(p.eggCracks(), (uint8_t)0);
  CHECK_EQ(p.registeredCount(), (uint16_t)0);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
}

// v1.3 regression: the egg hatched by itself after 3 min while the player
// was still choosing a starter, and the choice was lost
TEST(egg, no_eclosiona_mientras_se_elige_inicial) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.awaitingStarter());
  advance(p, 600);  // 10 hours of play
  CHECK_MSG(p.isEgg(), "the egg must NOT hatch during the choice");
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  p.chooseStarter(7);
  CHECK(!p.awaitingStarter());
  advance(p, 3);
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)7);
}

TEST(egg, eclosiona_sola_a_los_3_minutos) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(1);
  advance(p, 2);
  CHECK(p.isEgg());
  advance(p, 1);
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)1);
}

TEST(egg, tres_toques_eclosionan) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(4);
  p.eggTap();
  CHECK_EQ(p.eggCracks(), (uint8_t)1);
  CHECK(p.isEgg());
  p.eggTap();
  CHECK_EQ(p.eggCracks(), (uint8_t)2);
  CHECK(p.isEgg());
  p.eggTap();
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)4);
}

TEST(egg, eclosionar_sortea_genes_y_resetea_al_individuo) {
  Pet p;
  makePet(p, 4);
  CHECK_RANGE(p.geneAtk, 90, 110);
  CHECK_RANGE(p.geneDef, 90, 110);
  CHECK_RANGE(p.geneSpe, 90, 110);
  CHECK_EQ(p.trAtk, (uint8_t)0);
  CHECK_EQ(p.trDef, (uint8_t)0);
  CHECK_EQ(p.trSpe, (uint8_t)0);
  CHECK_EQ(p.bond, (uint8_t)0);
  CHECK_STREQ(p.nick, "");
  CHECK_MSG(p.isRegistered(4), "raising = registering in the pokedex");
  CHECK_EQ(p.registeredCount(), (uint16_t)1);
}

TEST(egg, tocar_huevo_no_hace_nada_si_ya_eclosiono) {
  Pet p;
  makePet(p, 4);
  uint8_t cracks = p.eggCracks();
  p.eggTap();
  CHECK_EQ(p.eggCracks(), cracks);
  CHECK_EQ(p.speciesId, (int16_t)4);
}

TEST(egg, rareza_del_huevo_es_valida) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK_RANGE(p.eggRarity(), (uint8_t)R_COMUN, (uint8_t)R_LEGENDARIO);
}

// ---------------------------------------------------------------- food
// a single berry, no tastes: +25 food and nothing else
TEST(feed, baya_sube_25_y_topa_en_100) {
  Pet p;
  makePet(p, 4);
  p.fullness = 50;
  p.joy = 50;
  p.feed();
  CHECK_EQ(p.fullness, (uint8_t)75);
  CHECK_EQ(p.joy, (uint8_t)50);
  CHECK(p.eating());
  p.feed();
  CHECK_EQ(p.fullness, (uint8_t)100);  // 100 instead of 105
}

TEST(feed, chuche_engorda) {
  Pet p;
  makePet(p, 4);
  p.fullness = 50;
  p.joy = 50;
  p.bag[ITEM_CANDY] = 1;
  p.feedCandy();
  CHECK_EQ(p.bag[ITEM_CANDY], (uint16_t)0);
  CHECK_EQ(p.fullness, (uint8_t)60);
  CHECK_EQ(p.joy, (uint8_t)62);
  CHECK_EQ(p.weight, (uint8_t)12);
}

TEST(feed, dormido_o_huevo_no_come) {
  Pet p;
  makePet(p, 4);
  p.fullness = 40;
  p.toggleLight();  // to sleep
  CHECK(p.sleeping);
  p.feed();
  p.feedCandy();
  CHECK_EQ(p.fullness, (uint8_t)40);

  Pet e;
  mockNvsReset();
  e.begin();
  e.chooseStarter(4);
  e.fullness = 40;
  e.feed();
  CHECK_EQ(e.fullness, (uint8_t)40);
}

// ---------------------------------------------------------------- tick
TEST(tick, despierto_baja_comida_2_y_energia_1_por_minuto) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100, 100);
  p.poops = 0;
  mockForceRandom(99);  // random(100) < 15 false: no poops
  advance(p, 10);
  mockClearForcedRandom();
  CHECK_EQ(p.fullness, (uint8_t)80);
  CHECK_EQ(p.energy, (uint8_t)90);
  CHECK_EQ(p.hygiene, (uint8_t)90);
  CHECK_EQ(p.joy, (uint8_t)90);
  CHECK_EQ(p.ageMinutes, (uint32_t)10);
  CHECK_EQ(p.poops, (uint8_t)0);
}

TEST(tick, las_barras_nunca_bajan_de_cero) {
  Pet p;
  makePet(p, 4);
  setStats(p, 5, 3, 2, 1);
  advance(p, 30);
  CHECK_EQ(p.fullness, (uint8_t)0);
  CHECK_EQ(p.joy, (uint8_t)0);
  CHECK_EQ(p.energy, (uint8_t)0);
  CHECK_EQ(p.hygiene, (uint8_t)0);
}

TEST(tick, dormir_recupera_energia_con_suelos) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 10, 100);
  p.toggleLight();
  advance(p, 20);
  CHECK_MSG(p.energy == 100, "while sleeping energy rises 6/min up to 100");
  CHECK_MSG(p.fullness > 80, "while sleeping hunger drops ~4x slower");
  advance(p, 2000);  // sleeping a lot: the floors protect
  CHECK_MSG(p.fullness >= 30, "food floor while sleeping = 30");
  CHECK_MSG(p.joy >= 35, "happiness floor while sleeping = 35");
  CHECK_MSG(p.hygiene >= 45, "hygiene floor while sleeping = 45");
  CHECK_EQ(p.careMistakes, (uint8_t)0);
}

TEST(tick, los_descuidos_topan_en_255) {
  Pet p;
  makePet(p, 4);
  p.careMistakes = 254;
  setStats(p, 0, 0, 0, 0);
  advance(p, 1);
  CHECK_EQ(p.careMistakes, (uint8_t)255);
  advance(p, 61);
  CHECK_MSG(p.careMistakes == 255, "uint8_t: without a cap it went back to 0 and erased every care mistake");
}

TEST(tick, sobrepeso_se_quema_solo) {
  Pet p;
  makePet(p, 4);
  p.weight = 30;
  advance(p, 30);
  CHECK_EQ(p.weight, (uint8_t)20);  // -1 every 3 minutes
}

TEST(tick, descuido_cuenta_una_vez_por_hora) {
  Pet p;
  makePet(p, 4);
  setStats(p, 0, 0, 0, 0);
  advance(p, 1);
  CHECK_EQ(p.careMistakes, (uint8_t)1);
  advance(p, 50);
  CHECK_MSG(p.careMistakes == 1, "the cooldown avoids counting the same care mistake every minute");
  advance(p, 11);
  CHECK_EQ(p.careMistakes, (uint8_t)2);
}

// v1.4 regression: a care mistake took 3 bond every 30 min and it was impossible
// to recover; now it takes 1 and never leaves it at 0
TEST(tick, descuido_enfria_el_vinculo_sin_arrasarlo) {
  Pet p;
  makePet(p, 4);
  p.bond = 50;
  setStats(p, 0, 0, 0, 0);
  advance(p, 1);
  CHECK_EQ(p.bond, (uint8_t)49);
  p.bond = 1;
  advance(p, 61);
  CHECK_MSG(p.bond == 1, "the bond doesn't fall below 1");
}

TEST(tick, buen_cuidado_3h_forja_resistencia) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.trDef, (uint8_t)0);
  for (int h = 0; h < RES_GROW_MIN; h++) {  // keep everything >= 40 for 3 h
    setStats(p, 100, 100, 100, 100);
    advance(p, 1);
  }
  CHECK_EQ(p.trDef, (uint8_t)1);
}

// issue #8: with the screen off (button, or off by itself after 5 min on battery) it takes a
// nap, but during the day the good care streak keeps counting (before, it stopped)
TEST(tick, la_resistencia_sigue_con_la_pantalla_apagada_de_dia) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = 1000u * 86400 + 15 * 3600;  // 3 in the afternoon
  p.screenNap(true);
  for (int m = 0; m < RES_GROW_MIN; m++) {
    setStats(p, 100, 100, 100, 100);
    advance(p, 1);
  }
  CHECK(p.sleeping);
  CHECK_EQ(p.trDef, (uint8_t)1);
}

// sleeping for real (light off, or at night) is still a pause
TEST(tick, dormido_de_verdad_la_resistencia_espera) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = 1000u * 86400 + 15 * 3600;
  p.toggleLight();
  for (int m = 0; m < RES_GROW_MIN; m++) {
    setStats(p, 100, 100, 100, 100);
    advance(p, 1);
  }
  CHECK_EQ(p.trDef, (uint8_t)0);
  Pet q;
  makePet(q, 4);
  q.lastSeenEpoch = 1000u * 86400 + 2 * 3600;  // 2 in the morning
  q.screenNap(true);
  for (int m = 0; m < RES_GROW_MIN; m++) {
    setStats(q, 100, 100, 100, 100);
    advance(q, 1);
  }
  CHECK_EQ(q.trDef, (uint8_t)0);
}

// the streak is saved: a reboot (power cut, reflash) doesn't throw it away
TEST(tick, la_racha_de_resistencia_sobrevive_a_un_reinicio) {
  Pet p;
  makePet(p, 4);
  for (int m = 0; m < 120; m++) {  // 2 h (it's saved every 5 min, when the loop flushes)
    setStats(p, 100, 100, 100, 100);
    advance(p, 1);
    p.flushSave();
  }
  Pet q;
  q.begin();
  for (int m = 0; m < RES_GROW_MIN - 120; m++) {  // the remaining hour
    setStats(q, 100, 100, 100, 100);
    advance(q, 1);
  }
  CHECK_EQ(q.trDef, (uint8_t)1);
}

// ---------------------------------------------------------------- levels
// The level goes with evolution (issue #8: a level 70 Bulbasaur that hadn't evolved made no
// sense): in each stage it rises up to the species' evolution level (the one from the games)
// just when it's due to evolve; afterwards, and in final forms, +1 every 4 h up to 100.
TEST(level, llega_al_nivel_de_evolucion_cuando_toca_evolucionar) {
  CHECK_EQ(levelOf(1, 0, 0), (uint16_t)1);                    // Bulbasaur evolves at 16
  CHECK_EQ(levelOf(1, 0, EVO1_AGE_MIN - 1), (uint16_t)15);
  CHECK_EQ(levelOf(1, 0, EVO1_AGE_MIN), (uint16_t)16);
  CHECK_EQ(levelOf(2, 1, EVO1_AGE_MIN), (uint16_t)16);        // Ivysaur: from 16 to 32 in 2 days
  CHECK_EQ(levelOf(2, 1, EVO2_AGE_MIN), (uint16_t)32);
  CHECK_EQ(levelOf(3, 2, EVO2_AGE_MIN), (uint16_t)32);        // Venusaur, final form
  CHECK_EQ(levelOf(3, 2, EVO2_AGE_MIN + LEVEL_SLOW_MIN), (uint16_t)33);
  CHECK_EQ(levelOf(3, 2, FAREWELL_AGE_MIN), (uint16_t)44);     // at 7 days, when saying goodbye
  // not evolving on time (care mistakes, "keep form"): it keeps rising slowly
  CHECK_EQ(levelOf(1, 0, EVO1_AGE_MIN + 2 * LEVEL_SLOW_MIN), (uint16_t)18);
  // the ones that never evolve (Mewtwo): +1 every 4 h from 1, capped at 100
  CHECK_EQ(levelOf(150, 0, 71 * 60), (uint16_t)18);
  CHECK_EQ(levelOf(150, 0, 400u * 24 * 60), (uint16_t)LEVEL_MAX);
  // ageForLevel: the first age with that level
  CHECK_EQ(ageForLevel(150, 0, 2), (uint32_t)LEVEL_SLOW_MIN);
  CHECK_EQ(levelOf(1, 0, ageForLevel(1, 0, 10)), (uint16_t)10);
  CHECK_EQ(levelOf(1, 0, ageForLevel(1, 0, 10) - 1), (uint16_t)9);
}

// in no species or stage does it drop while growing, and when evolving on time the new form starts
// where the previous one ended
TEST(level, nunca_baja_con_la_edad_ni_al_evolucionar_a_su_hora) {
  static const uint32_t T[3] = { EVO1_AGE_MIN, EVO2_AGE_MIN, EVO3_AGE_MIN };
  int fallos = 0;
  for (int d = 1; d <= DEX_COUNT && fallos < 5; d++) {
    for (uint8_t k = 0; k <= 2; k++) {
      uint16_t antes = 0;
      for (uint32_t m = 0; m <= 12u * 24 * 60; m += 30) {
        uint16_t l = levelOf(d, k, m);
        if (l < antes || l < 1 || l > LEVEL_MAX) {
          CHECK_MSG(false, std::string("drops or goes out of range: ") + DEX_TBL[d].name);
          fallos++;
          break;
        }
        antes = l;
      }
      int16_t sig[1 + NUM_DEX_BRANCHES];
      int n = 0;
      if (DEX_TBL[d].evolvesTo) sig[n++] = DEX_TBL[d].evolvesTo;
      for (int i = 0; i < NUM_DEX_BRANCHES; i++)
        if (DEX_BRANCHES[i].from == d) sig[n++] = DEX_BRANCHES[i].to;
      for (int i = 0; i < n && k < 2; i++)
        if (levelOf(sig[i], k + 1, T[k]) < levelOf(d, k, T[k]) && levelOf(d, k, T[k]) == DEX_TBL[d].evolveLevel) {
          CHECK_MSG(false, std::string("drops when evolving: ") + DEX_TBL[d].name);
          fallos++;
        }
    }
  }
  // from the egg it starts at 1 even if the species has a previous form (Pichu -> Pikachu)
  CHECK_EQ(levelOf(25, 0, 0), (uint16_t)1);
  CHECK_EQ(levelOf(25, 1, EVO1_AGE_MIN), (uint16_t)DEX_TBL[172].evolveLevel);
}

// evolving late (Caterpie at 7 and Metapod at 10: a slow stage) or with the potion: the
// level never drops, and the floor is saved
TEST(level, al_evolucionar_tarde_o_con_pocion_no_baja) {
  Pet p;
  makePet(p, 10);  // Caterpie
  p.ageMinutes = EVO1_AGE_MIN + 24 * 60;  // a day late
  setStats(p, 100, 100, 100, 100);
  uint16_t antes = p.level();
  CHECK_EQ(antes, (uint16_t)13);
  CHECK(p.canEvolveNow());
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)11);
  CHECK(p.level() >= antes);
  Pet q;
  q.begin();
  CHECK_EQ(q.level(), p.level());
  Pet r;
  makePet(r, 1);  // Bulbasaur, one day old and with the evolution potion
  r.ageMinutes = 24 * 60;
  r.bag[ITEM_POTION_EVO] = 1;
  CHECK(r.useEvoPotion());
  setStats(r, 100, 100, 100, 100);
  r.evolve();
  CHECK_EQ(r.speciesId, (int16_t)2);
  CHECK_EQ(r.level(), (uint16_t)16);  // jumps to the level Bulbasaur evolves at
}

// the card's bar: minutes into the level and how long it lasts
TEST(level, la_barra_del_siguiente_nivel) {
  Pet p;
  makePet(p, 150);
  p.ageMinutes = 60;
  uint32_t dentro = 0, tramo = 0;
  p.levelSpan(dentro, tramo);
  CHECK_EQ(dentro, (uint32_t)60);
  CHECK_EQ(tramo, (uint32_t)LEVEL_SLOW_MIN);
}

// ---------------------------------------------------------------- evolution
TEST(evolve, la_primera_a_los_3_dias_y_con_buen_cuidado) {
  Pet p;
  makePet(p, 4);  // CHARMANDER
  p.ageMinutes = EVO1_AGE_MIN - 1;
  CHECK(!p.canEvolveNow());
  p.ageMinutes = EVO1_AGE_MIN;
  CHECK(p.canEvolveNow());
  p.fullness = 39;  // one bar below 40 blocks it
  CHECK(!p.canEvolveNow());
  p.fullness = 40;
  CHECK(p.canEvolveNow());
}

TEST(evolve, la_segunda_a_los_5_dias) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = EVO1_AGE_MIN;
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)5);
  CHECK_EQ(p.evoCount, (uint8_t)1);
  mockAdvanceMillis(EVOLVE_ANIM_MS + 1);
  p.ageMinutes = EVO2_AGE_MIN - 1;
  CHECK(!p.canEvolveNow());
  p.ageMinutes = EVO2_AGE_MIN;
  CHECK(p.canEvolveNow());
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)6);
  CHECK_EQ(p.evoCount, (uint8_t)2);
}

TEST(evolve, el_que_nace_ya_evolucionado_cuenta_desde_su_primera) {
  Pet p;
  makePet(p, 25);  // PIKACHU hatched from the egg: its 1st evolution, at 3 days
  p.ageMinutes = EVO1_AGE_MIN;
  CHECK(p.canEvolveNow());
}

TEST(evolve, cada_descuido_retrasa_dos_horas) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = EVO1_AGE_MIN;
  p.careMistakes = 1;
  CHECK(!p.canEvolveNow());
  p.ageMinutes = EVO1_AGE_MIN + EVO_MISTAKE_MIN;
  CHECK(p.canEvolveNow());
}

TEST(evolve, muchos_descuidos_no_adelantan_la_evolucion) {
  Pet p;
  makePet(p, 4);
  p.careMistakes = 250;
  p.ageMinutes = EVO1_AGE_MIN;
  CHECK_MSG(!p.canEvolveNow(), "with 250 care mistakes it still has a way to go");
}

TEST(evolve, la_pocion_deja_evolucionar_ya_y_no_se_gasta_si_no_sirve) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = 60;
  p.bag[ITEM_POTION_EVO] = 1;
  CHECK(!p.canEvolveNow());
  CHECK(p.useEvoPotion());
  CHECK_EQ(p.bag[ITEM_POTION_EVO], (uint16_t)0);
  CHECK(p.canEvolveNow());
  CHECK(p.wantEvolveButton());
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)5);
  CHECK(!p.evoBoost);  // used up in this evolution
  // the next one waits its 5 days again
  mockAdvanceMillis(EVOLVE_ANIM_MS + 1);
  CHECK(!p.canEvolveNow());

  p.bag[ITEM_POTION_EVO] = 1;
  p.ageMinutes = EVO2_AGE_MIN;  // it already can: not needed
  CHECK(!p.useEvoPotion());
  CHECK_EQ(p.bag[ITEM_POTION_EVO], (uint16_t)1);
  Pet f;
  makePet(f, 6);  // CHARIZARD: final form
  f.bag[ITEM_POTION_EVO] = 1;
  CHECK(!f.useEvoPotion());
  CHECK_EQ(f.bag[ITEM_POTION_EVO], (uint16_t)1);
}

TEST(evolve, la_cuenta_viaja_con_la_granja) {
  Pet a;
  makePet(a, 4);
  a.evoCount = 1;
  a.evoBoost = true;
  PetRec r;
  a.exportRec(r);
  Pet b;
  makePet(b, 7);
  b.importRec(r);
  CHECK_EQ(b.evoCount, (uint8_t)1);
  CHECK(b.evoBoost);
}

TEST(evolve, no_evoluciona_dormido_ni_de_huevo_ni_en_ceremonia) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = EVO1_AGE_MIN;
  CHECK(p.canEvolveNow());
  p.toggleLight();
  CHECK(!p.canEvolveNow());
  p.toggleLight();
  p.startFarewell();
  CHECK(!p.canEvolveNow());

  Pet e;
  mockNvsReset();
  e.begin();
  CHECK(!e.canEvolveNow());
}

TEST(evolve, transforma_registra_y_anima) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = EVO1_AGE_MIN;
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)5);
  CHECK_EQ(p.prevSpeciesId, (int16_t)4);
  CHECK(p.isRegistered(5));
  CHECK(p.evolving());
  CHECK_RANGE(p.evolveT(), 0.0f, 1.0f);
  mockAdvanceMillis(EVOLVE_ANIM_MS + 1);
  CHECK(!p.evolving());
}

TEST(evolve, forma_final_no_evoluciona) {
  Pet p;
  makePet(p, 6);  // CHARIZARD
  p.ageMinutes = 200 * 60;
  CHECK(!p.canEvolveNow());
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)6);
}

TEST(evolve, eevee_se_ramifica_en_sus_ocho_evoluciones) {
  std::set<int> vistas;
  for (int seed = 1; seed <= 80; seed++) {
    randomSeed(seed);
    Pet p;
    makePet(p, 133);  // EEVEE
    p.ageMinutes = EVO1_AGE_MIN;
    CHECK(p.canEvolveNow());
    p.evolve();
    vistas.insert(p.speciesId);
    CHECK(p.isRegistered(p.speciesId));
  }
  CHECK(vistas == (std::set<int>{ 134, 135, 136, 196, 197, 470, 471, 700 }));
}

TEST(evolve, la_rama_prefiere_la_que_falta_en_la_pokedex) {
  for (int seed = 1; seed <= 12; seed++) {
    randomSeed(seed);
    Pet p;
    makePet(p, 44);  // GLOOM -> VILEPLUME (45) / BELLOSSOM (182)
    p.dexReg[(45 - 1) >> 3] |= (uint8_t)(1 << ((45 - 1) & 7));
    p.ageMinutes = EVO1_AGE_MIN;
    CHECK(p.canEvolveNow());
    p.evolve();
    CHECK_EQ(p.speciesId, (int16_t)182);
  }
}

TEST(evolve, boton_de_evolucion_se_pospone_al_declinar) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = EVO1_AGE_MIN;
  CHECK(p.wantEvolveButton());
  p.declineEvolve();
  CHECK_MSG(!p.wantEvolveButton(), "'keep form' removes the button");
  CHECK_MSG(p.canEvolveNow(), "but the evolution is still available");
  p.ageMinutes = EVO1_AGE_MIN + LEVEL_SLOW_MIN;  // levels up: offered again
  CHECK(p.wantEvolveButton());
}

// ---------------------------------------------------------------- stats
TEST(stats, formula_base_por_genes_mas_nivel_y_entreno) {
  Pet p;
  makePet(p, 4);  // CHARMANDER: atk 52, def 43, spe 65
  p.geneAtk = p.geneDef = p.geneSpe = 100;
  p.trAtk = p.trDef = p.trSpe = 0;
  p.ageMinutes = 0;  // level 1
  CHECK_EQ(p.atkStat(), (uint16_t)(52 + 1));
  CHECK_EQ(p.defStat(), (uint16_t)(43 + 1));
  CHECK_EQ(p.speStat(), (uint16_t)(65 + 1));
  p.ageMinutes = ageForLevel(4, 0, 10);  // level 10
  p.trAtk = 20;
  CHECK_EQ(p.atkStat(), (uint16_t)(52 + 10 + 20));
  p.geneAtk = 110;
  CHECK_EQ(p.atkStat(), (uint16_t)(52 * 110 / 100 + 10 + 20));
}

TEST(stats, el_huevo_no_tiene_stats) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK_EQ(p.atkStat(), (uint16_t)0);
  CHECK_EQ(p.defStat(), (uint16_t)0);
  CHECK_EQ(p.speStat(), (uint16_t)0);
}

TEST(potion, la_pocion_de_fuerza_sube_5_y_se_gasta) {
  Pet p;
  makePet(p, 4);
  p.bag[ITEM_POTION_STR] = 2;
  CHECK(p.usePotion(ITEM_POTION_STR));
  CHECK_EQ(p.trAtk, (uint8_t)POTION_GAIN);
  CHECK_EQ(p.bag[ITEM_POTION_STR], (uint16_t)1);
  CHECK(p.usePotion(ITEM_POTION_STR));
  CHECK_EQ(p.trAtk, (uint8_t)(2 * POTION_GAIN));
  CHECK_MSG(!p.usePotion(ITEM_POTION_STR), "without potions it does nothing");
  CHECK_EQ(p.trAtk, (uint8_t)(2 * POTION_GAIN));
}

TEST(potion, la_de_resistencia_sube_la_resistencia) {  // not sold: comes from leisure and the grass
  Pet p;
  makePet(p, 4);
  CHECK_EQ(ITEM_PRICE[ITEM_POTION_END], (uint16_t)0);
  CHECK(ITEM_POTION_END >= FUN_ITEM0);  // on the bag's harvest page
  p.bag[ITEM_POTION_END] = 1;
  CHECK(p.usePotion(ITEM_POTION_END));
  CHECK_EQ(p.trDef, (uint8_t)POTION_GAIN);
  CHECK_EQ(p.trAtk, (uint8_t)0);
  CHECK_EQ(p.trSpe, (uint8_t)0);
  CHECK_EQ(p.bag[ITEM_POTION_END], (uint16_t)0);
  p.trDef = 100;
  p.bag[ITEM_POTION_END] = 1;
  CHECK_MSG(!p.usePotion(ITEM_POTION_END), "at 100 it isn't used");
  CHECK_EQ(p.bag[ITEM_POTION_END], (uint16_t)1);
}

TEST(potion, la_de_velocidad_sube_la_velocidad) {
  Pet p;
  makePet(p, 4);
  p.bag[ITEM_POTION_SPD] = 1;
  CHECK(p.usePotion(ITEM_POTION_SPD));
  CHECK_EQ(p.trSpe, (uint8_t)POTION_GAIN);
  CHECK_EQ(p.trAtk, (uint8_t)0);
}

TEST(potion, topa_en_100_y_al_tope_no_se_gasta) {
  Pet p;
  makePet(p, 4);
  p.trAtk = 98;
  p.bag[ITEM_POTION_STR] = 2;
  CHECK(p.usePotion(ITEM_POTION_STR));
  CHECK_EQ(p.trAtk, (uint8_t)100);
  CHECK_MSG(!p.usePotion(ITEM_POTION_STR), "at 100 another isn't used");
  CHECK_EQ(p.bag[ITEM_POTION_STR], (uint16_t)1);
}

TEST(potion, un_huevo_no_puede_tomar_pociones) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.bag[ITEM_POTION_STR] = 1;
  CHECK(!p.usePotion(ITEM_POTION_STR));
  CHECK_EQ(p.bag[ITEM_POTION_STR], (uint16_t)1);
}

TEST(play, jugar_sube_felicidad_y_cansa) {
  Pet p;
  makePet(p, 4);
  setStats(p, 50, 50, 50, 50);
  p.play();
  CHECK_EQ(p.joy, (uint8_t)75);
  CHECK_EQ(p.energy, (uint8_t)40);
  CHECK_EQ(p.fullness, (uint8_t)45);
  CHECK(p.showHeart());
}

TEST(care, limpiar_quita_cacas_y_deja_higiene_a_tope) {
  Pet p;
  makePet(p, 4);
  p.poops = 3;
  p.hygiene = 10;
  p.clean();
  CHECK_EQ(p.poops, (uint8_t)0);
  CHECK_EQ(p.hygiene, (uint8_t)100);
}

TEST(care, mimar_sube_felicidad_y_vinculo) {
  Pet p;
  makePet(p, 4);
  p.joy = 50;
  p.caress();
  CHECK_EQ(p.joy, (uint8_t)55);
  CHECK_EQ(p.bond, (uint8_t)1);
  CHECK(p.showHeart());
}

TEST(care, el_vinculo_tiene_tope_diario) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 50; i++) p.play();  // +2 bond each time
  CHECK_MSG(p.bond <= 20, "cap of 20 bond points a day");
  CHECK_EQ(p.bond, (uint8_t)20);
}

TEST(mood, refleja_el_estado) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80, 80);
  CHECK_EQ((int)p.mood(), (int)MOOD_HAPPY);
  p.joy = 20;
  CHECK_EQ((int)p.mood(), (int)MOOD_SAD);
  p.joy = 80;
  p.feed();
  CHECK_EQ((int)p.mood(), (int)MOOD_EATING);
  mockAdvanceMillis(EAT_ANIM_MS + 1);
  p.toggleLight();
  CHECK_EQ((int)p.mood(), (int)MOOD_SLEEPING);
}

// ---------------------------------------------------------------- illness
// well cared for (clean, not overweight, high needs) it never gets sick
TEST(sick, bien_cuidado_no_enferma) {
  Pet p;
  makePet(p, 4);
  randomSeed(11);
  for (int i = 0; i < 1500; i++) {
    setStats(p, 90, 90, 90, 90);
    p.poops = 0;
    advance(p, 1);
    CHECK_MSG(!p.sick, "sick for no reason");
  }
}

TEST(sick, con_cacas_acaba_enfermando) {
  Pet p;
  makePet(p, 4);
  randomSeed(12);
  for (int i = 0; i < 3000 && !p.sick; i++) {
    setStats(p, 90, 90, 90, 90);
    p.poops = 3;
    advance(p, 1);
  }
  CHECK_MSG(p.sick, "3 poops for 50 h and never sick");
}

TEST(sick, la_medicina_cura_y_amarga) {
  Pet p;
  makePet(p, 4);
  p.sick = true;
  p.sickMinutes = 30;
  p.joy = 60;
  p.bag[ITEM_MEDICINE] = 1;
  p.giveMedicine();
  CHECK(!p.sick);
  CHECK_EQ(p.bag[ITEM_MEDICINE], (uint16_t)0);
  CHECK_EQ(p.sickMinutes, (uint16_t)0);
  CHECK_EQ(p.joy, (uint8_t)55);
}

TEST(sick, la_medicina_a_un_sano_no_hace_nada) {
  Pet p;
  makePet(p, 4);
  p.joy = 60;
  p.bag[ITEM_MEDICINE] = 1;
  p.giveMedicine();
  CHECK(!p.sick);
  CHECK_EQ(p.joy, (uint8_t)60);
  CHECK_EQ(p.bag[ITEM_MEDICINE], (uint16_t)1);  // not used up
}

TEST(sick, sin_medicina_en_la_mochila_no_se_cura) {
  Pet p;
  makePet(p, 4);
  p.sick = true;
  p.giveMedicine();
  CHECK(p.sick);
}

TEST(sick, sin_curar_cuenta_un_descuido_cada_2_horas) {
  Pet p;
  makePet(p, 4);
  p.sick = true;
  p.points = 0;  // no points or medicine: it can't cure itself
  p.bag[ITEM_MEDICINE] = 0;
  uint8_t antes = p.careMistakes;
  for (int i = 0; i < 2 * SICK_MISTAKE_MIN; i++) {
    setStats(p, 90, 90, 90, 90);  // no other care mistakes
    p.poops = 0;
    advance(p, 1);
  }
  CHECK(p.sick);  // without medicine or points it doesn't cure itself
  CHECK_EQ(p.careMistakes, (uint8_t)(antes + 2));
}

// one minute with the same seed, healthy and sick (the simulated clock is global:
// each pet is created and advanced separately)
static void unMinuto(Pet &p, bool enfermo) {
  makePet(p, 4);
  p.sick = enfermo;
  setStats(p, 80, 80, 80, 100);
  p.poops = 0;
  randomSeed(5);
  advance(p, 1);
}

TEST(sick, enfermo_la_comida_y_el_animo_caen_mas_rapido) {
  Pet sano, malo;
  unMinuto(sano, false);
  unMinuto(malo, true);
  CHECK_EQ(malo.fullness, (uint8_t)(sano.fullness - 1));
  CHECK_EQ(malo.joy, (uint8_t)(sano.joy - 1));
}

TEST(sick, dormido_ni_enferma_ni_cuenta_el_tiempo) {
  Pet p;
  makePet(p, 4);
  p.toggleLight();
  CHECK(p.sleeping);
  randomSeed(13);
  for (int i = 0; i < 600; i++) {
    p.poops = 3;
    p.weight = 90;
    advance(p, 1);
  }
  CHECK(!p.sick);
  p.sick = true;
  p.sickMinutes = 10;
  advance(p, 300);
  CHECK_EQ(p.sickMinutes, (uint16_t)10);
}

TEST(sick, apagado_no_enferma) {
  Pet p;
  makePet(p, 4);
  p.poops = 3;
  p.weight = 90;
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 3 * 86400);  // 3 days off
  CHECK(!p.sick);
}

TEST(sick, se_guarda_y_se_recupera) {
  Pet p;
  makePet(p, 4);
  p.sick = true;
  p.sickMinutes = 77;
  p.bag[ITEM_CANDY] = 1;
  p.feedCandy();  // any action saves
  Pet q;
  q.begin();
  CHECK(q.sick);
  CHECK_EQ(q.sickMinutes, (uint16_t)77);
}

TEST(sick, un_huevo_nuevo_nace_sano) {
  Pet p;
  makePet(p, 4);
  p.sick = true;
  p.newEgg();
  CHECK(!p.sick);
  CHECK_EQ(p.sickMinutes, (uint16_t)0);
}

// ---------------------------------------------------------------- farm
static void aLaGranja(Pet &p, int16_t dex) {
  p.farmReg[(dex - 1) >> 3] |= (uint8_t)(1 << ((dex - 1) & 7));
}

TEST(backup, conserva_al_compañero_si_su_especie_falta_en_la_copia_y_la_granja) {
  Pet p;
  makePet(p, 4);
  CHECK(p.keepOnRestore(7));
  CHECK(p.keepOnRestore(-1));  // copia sin compañero
  CHECK(!p.keepOnRestore(4));
  aLaGranja(p, 4);
  CHECK(!p.keepOnRestore(7));
}

TEST(farm, ya_tiene_uno_si_esta_en_la_granja_es_el_compañero_o_sale_del_huevo) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.awaitingStarter());
  CHECK(!p.ownsSpecies(1));  // eligiendo inicial: nada
  p.chooseStarter(4);
  CHECK(p.isEgg());
  CHECK(p.ownsSpecies(4));   // lo que saldra del huevo
  CHECK(!p.ownsSpecies(7));
  makePet(p, 4);
  CHECK(p.ownsSpecies(4));   // el compañero
  CHECK(!p.ownsSpecies(7));
  aLaGranja(p, 7);
  CHECK(p.ownsSpecies(7));   // en la granja
  CHECK(!p.ownsSpecies(0));
  CHECK(!p.ownsSpecies(-1));
  p.vacant = true;
  CHECK(!p.ownsSpecies(4));  // hueco: sin compañero
  CHECK(p.ownsSpecies(7));
}

TEST(backup, otro_de_la_misma_especie_tambien_pasa_a_la_granja) {
  Pet p;
  makePet(p, 4);
  p.bornEpoch = 2000000;
  CHECK(p.keepOnRestore(4, 1000000));   // otro nacimiento: es otro, se guarda (antes se perdia)
  CHECK(!p.keepOnRestore(4, 2000000));  // el mismo que el de la copia: vuelve con ella
  CHECK(!p.keepOnRestore(4, 0));        // copia vieja sin fecha: como antes, se toma por el mismo
  p.bornEpoch = 0;
  CHECK(!p.keepOnRestore(4, 1000000));
  p.bornEpoch = 2000000;
  aLaGranja(p, 4);
  CHECK(!p.keepOnRestore(4, 1000000));  // ya hay uno en la granja: no cabe otro
}

TEST(backup, al_elegir_inicial_o_con_un_huevo_no_hay_compañero_que_guardar) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.awaitingStarter());
  CHECK(!p.keepOnRestore(7));
  p.chooseStarter(4);
  CHECK(p.isEgg());
  CHECK(!p.keepOnRestore(7));
}

TEST(backup, con_hueco_o_en_plena_despedida_no_guarda_al_compañero) {
  Pet p;
  makePet(p, 4);
  p.vacant = true;
  CHECK(!p.keepOnRestore(7));
  p.vacant = false;
  p.startFarewell();
  CHECK(!p.keepOnRestore(7));
}

TEST(farm, un_huevo_nunca_sale_de_una_especie_de_la_granja) {
  Pet p;
  makePet(p, 4);
  // all the common ones on the farm except Pidgey (16): from a common one only
  for (int d = 1; d <= DEX_COUNT; d++)
    if (DEX_TBL[d].rarity == R_COMUN && d != 16) aLaGranja(p, d);
  for (int i = 0; i < 500; i++) {
    randomSeed(i * 7919 + 3);
    int16_t d = p.pickEggSpecies();
    CHECK_MSG(!p.inFarm(d), "a species already on the farm came out");
    if (DEX_TBL[d].rarity == R_COMUN) CHECK_EQ(d, (int16_t)16);
  }
}

// issue #20: the SD farm belongs to another, more advanced game (a backup was restored) and has
// all of Kanto's. Before, repeated classic starters came out and even Pichu (Johto, closed)
static bool esBase(int16_t d) { return DEX_TBL[d].rarity >= R_COMUN && DEX_TBL[d].rarity <= R_LEGENDARIO; }

TEST(farm, con_toda_kanto_en_la_granja_salen_las_que_faltan) {
  Pet p;
  makePet(p, 4);
  static const int16_t FALTAN[] = { 23, 37, 46, 58, 77, 95, 104, 123, 129, 147 };  // 10 of the 63
  memset(p.dexReg, 0xFF, sizeof(p.dexReg));  // the rest, with their whole lines, registered
  for (int16_t d : FALTAN) p.dexReg[(d - 1) >> 3] &= (uint8_t)~(1 << ((d - 1) & 7));
  for (int d = 1; d <= 151; d++)
    if (esBase(d)) aLaGranja(p, d);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)1);  // 10 missing: Johto stays closed
  for (int i = 0; i < 500; i++) {
    randomSeed(i * 7919 + 11);
    int16_t d = p.pickEggSpecies(EGG_COMMON);
    CHECK_MSG(d >= 1 && d <= 151, "one from a closed region came out");
    CHECK_MSG(esBase(d), "only bases come out of an egg");
    bool falta = false;
    for (int16_t f : FALTAN) falta |= (f == d);
    CHECK_MSG(falta, "repeated and already registered: better one of the missing ones");
  }
}

TEST(farm, con_las_abiertas_en_la_granja_no_sale_de_una_cerrada) {
  static const uint8_t KINDS[] = { EGG_COMMON, EGG_RARE, EGG_LEGEND, EGG_WATER };
  Pet p;
  makePet(p, 4);
  for (int d = 1; d <= 151; d++)
    if (esBase(d)) aLaGranja(p, d);
  for (int i = 0; i < 400; i++) {
    randomSeed(i * 31 + 7);
    int16_t d = p.pickEggSpecies(KINDS[i % 4]);
    CHECK_MSG(d >= 1 && d <= 151, "only Kanto open: not even Pichu (172)");
    CHECK(esBase(d));
  }
  for (int d = 1; d <= 151; d++)  // Kanto's egg ones registered: Johto opens
    if (DEX_TBL[d].rarity == R_COMUN || DEX_TBL[d].rarity == R_RARO)
      p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
  CHECK_EQ(p.unlockedRegions(), (uint8_t)2);
  for (int d = 152; d <= 251; d++)
    if (esBase(d)) aLaGranja(p, d);
  for (int i = 0; i < 400; i++) {
    randomSeed(i * 31 + 7);
    int16_t d = p.pickEggSpecies(KINDS[i % 4]);
    CHECK_MSG(d >= 1 && d <= 251, "one from a closed region came out");
    CHECK(esBase(d));
  }
}

TEST(farm, huevo_de_agua_con_todas_las_de_agua_en_la_granja) {
  Pet p;
  makePet(p, 4);
  for (int d = 1; d <= 151; d++)
    if (esBase(d) && typeOf(d) == TY_WATER) aLaGranja(p, d);
  for (int i = 0; i < 300; i++) {
    randomSeed(i * 131 + 3);
    int16_t d = p.pickEggSpecies(EGG_WATER);
    CHECK_MSG(!p.inFarm(d), "better a new one of another type than a repeated one");
    CHECK(d >= 1 && d <= 151);
    CHECK(esBase(d));
  }
}

// issue #20, third part: all of Kanto's common ones already on the farm and 6 rare ones missing to open
// Johto. The common egg almost always draws common, and of the common ones only repeats were left (which don't fit
// on the farm: they had to be released). Better a new rare one, which is what opens the next region
static const int16_t RARAS_QUE_FALTAN[] = { 58, 95, 115, 123, 132, 147 };

static void comunesEnLaGranja(Pet &p) {
  makePet(p, 4);
  for (int16_t d = 1; d <= 151; d++) {
    uint8_t ra = DEX_TBL[d].rarity;
    if (ra != R_COMUN && ra != R_RARO) continue;
    bool falta = false;
    for (int16_t f : RARAS_QUE_FALTAN) falta |= (f == d);
    if (falta) continue;
    p.registerSpecies(d, false);
    aLaGranja(p, d);
  }
}

TEST(farm, sin_comunes_nuevas_el_huevo_trae_una_rara_nueva) {
  static const uint8_t KINDS[] = { EGG_COMMON, EGG_WATER };
  Pet p;
  comunesEnLaGranja(p);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)1);
  int raras = 0;
  for (int i = 0; i < 400; i++) {
    randomSeed(i * 7919 + 17);
    int16_t d = p.pickEggSpecies(KINDS[i % 2]);
    CHECK_MSG(!p.inFarm(d), "a repeat that doesn't fit on the farm came out");
    CHECK_MSG(d >= 1 && d <= 151, "only Kanto open");
    CHECK(esBase(d));
    raras += DEX_TBL[d].rarity == R_RARO;
  }
  CHECK_MSG(raras > 300, "almost all, rare ones from the missing ones (some legendary by the draw)");
}

// the same with the egg from an old backup: when reading the farm it doesn't stay a repeat
TEST(farm, el_huevo_de_una_copia_vieja_sin_comunes_nuevas_trae_una_rara) {
  static uint8_t sh[PET_DEX_BYTES];
  memset(sh, 0, sizeof(sh));
  int probados = 0;
  for (int seed = 1; seed <= 60; seed++) {
    Pet p;
    makePet(p, 4);
    p.registerSpecies(5, false);
    randomSeed(seed);
    p.newEgg(EGG_COMMON);
    if (p.eggRarity() != R_COMUN) continue;
    Pet a;  // the species it carried
    a.begin();
    a.eggTap(); a.eggTap(); a.eggTap();
    int16_t antes = a.speciesId;
    for (int16_t d = 1; d <= 151; d++) {  // afterwards, all the common ones and the rare ones except 6 to the farm
      uint8_t ra = DEX_TBL[d].rarity;
      bool falta = false;
      for (int16_t f : RARAS_QUE_FALTAN) falta |= (f == d);
      if ((ra == R_COMUN || ra == R_RARO) && !falta) aLaGranja(p, d);
    }
    CHECK(p.inFarm(antes));
    p.farmLoaded(sh);
    CHECK(p.isEgg());
    Pet q;
    q.begin();
    q.eggTap(); q.eggTap(); q.eggTap();
    CHECK_MSG(!p.inFarm(q.speciesId), "it stayed a repeat");
    CHECK_EQ(DEX_TBL[q.speciesId].rarity, (uint8_t)R_RARO);
    probados++;
  }
  CHECK(probados >= 20);
}

// issue #20, second part: the restored backup was older than the card's farm (the farm
// isn't in the backup). Its Pokedex didn't have what reached the farm later: Johto didn't open and the
// eggs could only bring repeats. When reading the farm, what's in it counts in the Pokedex
static void marcar(uint8_t *bits, int16_t dex) { bits[(dex - 1) >> 3] |= (uint8_t)(1 << ((dex - 1) & 7)); }

TEST(farm, al_leer_la_granja_sus_especies_entran_en_la_pokedex) {
  Pet p;
  makePet(p, 4);
  p.registerSpecies(5, false);  // a game in progress
  static uint8_t sh[PET_DEX_BYTES];
  memset(sh, 0, sizeof(sh));
  for (int d = 1; d <= 151; d++)
    if (esBase(d)) aLaGranja(p, d);
  marcar(sh, 7);  // Squirtle, shiny on the farm
  CHECK_EQ(p.unlockedRegions(), (uint8_t)1);
  p.farmLoaded(sh);
  for (int d = 1; d <= 151; d++)
    if (esBase(d)) CHECK(p.isRegistered(d));
  CHECK(p.isShinyRegistered(7));
  CHECK(!p.isShinyRegistered(1));
  CHECK_EQ(p.unlockedRegions(), (uint8_t)2);  // Johto open
  for (int i = 0; i < 300; i++) {
    randomSeed(i * 7919 + 5);
    int16_t d = p.pickEggSpecies(EGG_COMMON);
    CHECK_MSG(!p.inFarm(d), "with Johto open there are new ones: no repeats");
  }
  Pet q;  // and it's saved
  q.begin();
  CHECK(q.isRegistered(150));
}

// a new board before RESTORE (only the starter, or not even that) isn't filled with the card's
// farm: the daily backup would take it for a real game and overwrite the only good backup
TEST(farm, una_partida_recien_empezada_no_toma_la_granja) {
  static uint8_t sh[PET_DEX_BYTES];
  memset(sh, 0, sizeof(sh));
  Pet p;
  makePet(p, 4);
  for (int d = 1; d <= 151; d++)
    if (esBase(d)) aLaGranja(p, d);
  p.farmLoaded(sh);
  CHECK_EQ(p.registeredCount(), (uint16_t)1);
  mockNvsReset();
  Pet q;
  q.begin();
  CHECK(q.awaitingStarter());
  for (int d = 1; d <= 151; d++)
    if (esBase(d)) aLaGranja(q, d);
  q.farmLoaded(sh);
  CHECK_EQ(q.registeredCount(), (uint16_t)0);
  CHECK(q.awaitingStarter());
}

// the backup's egg already had its species (it's chosen when the egg is laid), and that same pokemon could
// hatch later on the old board and go to the farm: when reading the farm another one is chosen, of its rarity
TEST(farm, el_huevo_de_una_copia_vieja_no_trae_una_de_la_granja) {
  static uint8_t sh[PET_DEX_BYTES];
  memset(sh, 0, sizeof(sh));
  for (int seed = 1; seed <= 40; seed++) {
    Pet p;
    makePet(p, 4);
    p.registerSpecies(5, false);
    randomSeed(seed);
    p.newEgg(seed % 3 ? EGG_COMMON : EGG_RARE);
    uint8_t rar = p.eggRarity();
    Pet a;  // the species it carried (when opening it in another copy of the game)
    a.begin();
    a.eggTap(); a.eggTap(); a.eggTap();
    int16_t antes = a.speciesId;
    aLaGranja(p, antes);
    p.farmLoaded(sh);
    CHECK(p.isEgg());
    CHECK_EQ(p.eggRarity(), rar);
    Pet q;  // the new one is saved
    q.begin();
    q.eggTap(); q.eggTap(); q.eggTap();
    CHECK_MSG(q.speciesId != antes, "the species already on the farm comes out");
    CHECK_MSG(!p.inFarm(q.speciesId), "another one that isn't on the farm either");
    CHECK_EQ(DEX_TBL[q.speciesId].rarity, rar);
  }
}

TEST(farm, el_primer_huevo_es_clasico_aunque_la_granja_este_llena) {
  for (int seed = 1; seed <= 20; seed++) {
    randomSeed(seed);
    mockNvsReset();
    Pet p;
    p.begin();
    for (int d = 1; d <= DEX_COUNT; d++)  // another game's farm
      if (esBase(d)) aLaGranja(p, d);
    int16_t d = p.pickEggSpecies();
    bool classic = false;
    for (int i = 0; i < NUM_CLASSIC_DEX; i++)
      if (CLASSIC_DEX[i] == d) classic = true;
    CHECK_MSG(classic, "with no pokedex, only classic starters come out");
  }
}

TEST(farm, no_evoluciona_a_una_especie_de_la_granja) {
  Pet p;
  makePet(p, 4);  // CHARMANDER -> CHARMELEON (5)
  p.ageMinutes = EVO1_AGE_MIN;
  CHECK(p.canEvolveNow());
  aLaGranja(p, 5);
  CHECK_MSG(!p.canEvolveNow(), "Charmeleon is on the farm");
  CHECK(!p.wantEvolveButton());
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)4);
}

// the "成长" card says why the evolve button is off
TEST(evolve, la_ficha_sabe_por_que_no_evoluciona) {
  Pet p;
  makePet(p, 4);  // CHARMANDER -> CHARMELEON (5)
  p.ageMinutes = EVO1_AGE_MIN - 1;
  CHECK_EQ((int)p.evoBlock(), (int)EVO_WAIT);
  p.ageMinutes = EVO1_AGE_MIN;
  CHECK_EQ((int)p.evoBlock(), (int)EVO_OK);
  p.joy = 39;
  CHECK_EQ((int)p.evoBlock(), (int)EVO_NEEDS);
  p.joy = 40;
  p.sleeping = true;
  CHECK_EQ((int)p.evoBlock(), (int)EVO_ASLEEP);
  CHECK(!p.canEvolveNow());
  p.sleeping = false;
  aLaGranja(p, 5);
  CHECK_EQ((int)p.evoBlock(), (int)EVO_FARM);
  CHECK(!p.canEvolveNow());
  Pet f;
  makePet(f, 6);  // CHARIZARD: final form
  f.ageMinutes = EVO2_AGE_MIN;
  CHECK_EQ((int)f.evoBlock(), (int)EVO_FINAL);
}

TEST(evolve, con_la_pocion_no_espera_pero_si_pide_las_necesidades) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = 10;
  p.bag[ITEM_POTION_EVO] = 1;
  CHECK(p.useEvoPotion());
  CHECK_EQ((int)p.evoBlock(), (int)EVO_OK);
  p.hygiene = 10;
  CHECK_EQ((int)p.evoBlock(), (int)EVO_NEEDS);
}

TEST(farm, la_rama_evita_la_de_la_granja_aunque_falte_en_la_pokedex) {
  for (int seed = 1; seed <= 12; seed++) {
    randomSeed(seed);
    Pet p;
    makePet(p, 44);  // GLOOM -> VILEPLUME (45) / BELLOSSOM (182)
    aLaGranja(p, 182);
    p.ageMinutes = EVO1_AGE_MIN;
    p.evolve();
    CHECK_EQ(p.speciesId, (int16_t)45);
  }
}

TEST(farm, con_todas_las_ramas_en_la_granja_no_evoluciona) {
  Pet p;
  makePet(p, 44);
  aLaGranja(p, 45);
  aLaGranja(p, 182);
  p.ageMinutes = 40 * 60;
  CHECK(!p.canEvolveNow());
}

TEST(farm, guardar_y_sacar_conserva_al_individuo) {
  Pet p;
  makePet(p, 25);
  p.shiny = true;
  p.ageMinutes = 1234;
  p.geneAtk = 93; p.trSpe = 17; p.bond = 42; p.careMistakes = 3;
  p.sick = true; p.sickMinutes = 50;
  p.rename("PIKA");
  PetRec r;
  p.exportRec(r);
  CHECK_EQ((int)r.ver, PET_REC_VER);

  Pet q;
  makePet(q, 1);
  q.importRec(r);
  CHECK_EQ(q.speciesId, (int16_t)25);
  CHECK(q.shiny);
  CHECK_EQ(q.ageMinutes, (uint32_t)1234);
  CHECK_EQ(q.geneAtk, (uint8_t)93);
  CHECK_EQ(q.trSpe, (uint8_t)17);
  CHECK_EQ(q.bond, (uint8_t)42);
  CHECK_EQ(q.careMistakes, (uint8_t)3);
  CHECK(q.sick);
  CHECK_EQ(q.sickMinutes, (uint16_t)50);
  CHECK_STREQ(q.nick, "PIKA");
  CHECK(q.fromFarm);
  CHECK(!q.isEgg());
}

TEST(farm, sacado_de_la_granja_no_aplica_tiempo_al_volver) {
  Pet p;
  makePet(p, 25);
  p.ageMinutes = 500;
  PetRec r;
  p.exportRec(r);
  mockAdvanceMillis(100u * PET_TICK_MS);  // time spent "on the farm"
  Pet q;
  makePet(q, 1);
  mockAdvanceMillis(50u * PET_TICK_MS);
  q.importRec(r);
  q.update(millis());  // no pending ticks
  CHECK_EQ(q.ageMinutes, (uint32_t)500);
}

TEST(farm, recoger_es_un_final_neutro_y_trae_huevo) {
  Pet p;
  makePet(p, 4);
  p.fromFarm = true;
  p.startCollect();
  CHECK_EQ((int)p.ceremony, (int)CER_COLLECT);
  CHECK_EQ((int)p.lastEnd, (int)CER_COLLECT);
  mockAdvanceMillis(CEREMONY_MS + 10);
  p.update(millis());
  CHECK(p.isEgg());
  CHECK(!p.fromFarm);
}

TEST(farm, el_flag_de_la_granja_se_guarda) {
  Pet p;
  makePet(p, 4);
  PetRec r;
  p.exportRec(r);
  p.importRec(r);  // saves
  Pet q;
  q.begin();
  CHECK(q.fromFarm);
}

// ---------------------------------------------------------------- shop
TEST(shop, se_empieza_con_10_puntos) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK_EQ(p.points, (int32_t)START_POINTS);
  CHECK_EQ(START_POINTS, 10);
}

TEST(shop, comprar_descuenta_y_llena_la_mochila) {
  Pet p;
  makePet(p, 4);
  p.points = 12;
  CHECK(p.buy(ITEM_EGG_COMMON));
  CHECK_EQ(p.points, (int32_t)2);
  CHECK_EQ(p.bag[ITEM_EGG_COMMON], (uint16_t)1);
  CHECK(p.buy(ITEM_CANDY));
  CHECK_EQ(p.points, (int32_t)0);
  CHECK_MSG(!p.buy(ITEM_CANDY), "without points you can't buy");
  CHECK_EQ(p.bag[ITEM_CANDY], (uint16_t)1);
}

TEST(shop, los_precios_son_los_acordados) {
  CHECK_EQ(ITEM_PRICE[ITEM_CANDY], (uint16_t)2);
  CHECK_EQ(ITEM_PRICE[ITEM_MEDICINE], (uint16_t)3);
  CHECK_EQ(ITEM_PRICE[ITEM_POTION_STR], (uint16_t)5);
  CHECK_EQ(ITEM_PRICE[ITEM_POTION_SPD], (uint16_t)5);
  CHECK_EQ(ITEM_PRICE[ITEM_SHINY_CHARM], (uint16_t)50);
  CHECK_EQ(ITEM_PRICE[ITEM_EGG_COMMON], (uint16_t)10);
  CHECK_EQ(ITEM_PRICE[ITEM_EGG_RARE], (uint16_t)30);
  CHECK_EQ(ITEM_PRICE[ITEM_EGG_LEGEND], (uint16_t)100);
  CHECK_EQ(ITEM_PRICE[ITEM_POTION_EVO], (uint16_t)100);
  CHECK_EQ(ITEM_PRICE[ITEM_MINT], (uint16_t)50);
  CHECK_EQ(ITEM_PRICE[ITEM_SHINY_CANDY], (uint16_t)500);
}

// the shop sells what's in SHOP_LIST (the usual 10, the mint and the shiny candy), and only that has a price
TEST(shop, solo_lo_de_la_lista_tiene_precio) {
  CHECK_EQ(SHOP_COUNT, 12);
  CHECK_EQ((int)SHOP_LIST[SHOP_COUNT - 2], (int)ITEM_MINT);
  CHECK_EQ((int)SHOP_LIST[SHOP_COUNT - 1], (int)ITEM_SHINY_CANDY);
  for (int i = 0; i < ITEM_COUNT; i++) {
    bool enLista = false;
    for (int k = 0; k < SHOP_COUNT; k++) enLista |= SHOP_LIST[k] == i;
    CHECK_MSG(enLista == (ITEM_PRICE[i] > 0), std::to_string(i));
  }
  Pet p;
  makePet(p, 4);
  p.points = 1000;
  CHECK_MSG(!p.buy(ITEM_FISH), "the leisure stuff isn't sold");
  CHECK_MSG(!p.buy(ITEM_POTION_END), "nor the endurance potion");
  CHECK(!p.buy(ITEM_COUNT));
  CHECK_EQ(p.points, (int32_t)1000);
}

TEST(shop, la_menta_cuesta_50) {
  Pet p;
  makePet(p, 4);
  p.points = 49;
  CHECK_MSG(!p.buy(ITEM_MINT), "49 isn't enough");
  CHECK_EQ(p.points, (int32_t)49);
  CHECK_EQ(p.bag[ITEM_MINT], (uint16_t)0);
  p.points = 50;
  CHECK(p.buy(ITEM_MINT));
  CHECK_EQ(p.points, (int32_t)0);
  CHECK_EQ(p.bag[ITEM_MINT], (uint16_t)1);
}

// the harvest page keeps its 10 (fruits .. endurance potion): the mint doesn't
TEST(shop, la_menta_no_esta_en_la_cosecha) {
  CHECK_EQ(FUN_ITEMS, 10);
  CHECK_EQ((int)(FUN_ITEM0 + FUN_ITEMS - 1), (int)ITEM_POTION_END);
  CHECK(ITEM_MINT >= FUN_ITEM0 + FUN_ITEMS);
  CHECK(ITEM_SHINY_CANDY >= FUN_ITEM0 + FUN_ITEMS);
  CHECK_EQ((int)ITEM_MINT, (int)ITEM_COUNT - 2);         // at the end: the saved bag still lines up
  CHECK_EQ((int)ITEM_SHINY_CANDY, (int)ITEM_COUNT - 1);
}

TEST(shop, puntos_y_mochila_se_guardan) {
  Pet p;
  makePet(p, 4);
  p.points = 77;
  CHECK(p.buy(ITEM_MEDICINE));
  Pet q;
  q.begin();
  CHECK_EQ(q.points, (int32_t)74);
  CHECK_EQ(q.bag[ITEM_MEDICINE], (uint16_t)1);
}

TEST(shop, los_puntos_no_bajan_de_cero) {
  Pet p;
  makePet(p, 4);
  p.points = 3;
  p.addPoints(-10);
  CHECK_EQ(p.points, (int32_t)0);
  p.addPoints(25);
  CHECK_EQ(p.points, (int32_t)25);
}

// after an ending no egg comes out by itself: the slot waits for an egg from the bag
static void dejarHueco(Pet &p) {
  makePet(p, 6);
  p.startCollect();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

TEST(egg, sin_huevo_en_la_mochila_el_hueco_sigue_vacio) {
  Pet p;
  dejarHueco(p);
  CHECK(p.vacant);
  uint32_t edad = p.ageMinutes;
  advance(p, 600);
  CHECK(p.vacant);
  CHECK_EQ(p.ageMinutes, edad);  // with no companion time doesn't pass
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK_MSG(p.vacant && p.speciesId < 0, "tapping the empty slot does nothing");
  CHECK(!p.hatchEgg(EGG_COMMON));
}

TEST(egg, abrir_un_huevo_de_la_mochila) {
  Pet p;
  dejarHueco(p);
  p.bag[ITEM_EGG_RARE] = 1;
  CHECK(p.hatchEgg(EGG_RARE));
  CHECK(!p.vacant);
  CHECK(p.isEgg());
  CHECK_EQ(p.bag[ITEM_EGG_RARE], (uint16_t)0);
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK(!p.isEgg());
}

// the empty slot has two ways out: an egg from the bag or one from the farm. Before, the slot
// counted as an egg and the farm said "open the egg first": with no eggs or points, stuck
TEST(farm, sin_compañero_se_saca_uno_de_la_granja) {
  Pet p;
  dejarHueco(p);
  CHECK(p.vacant);
  CHECK(p.canTakeFromFarm());
  Pet g;
  makePet(g, 25);
  PetRec r;
  g.exportRec(r);
  p.importRec(r);
  CHECK(!p.vacant);
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)25);
  CHECK(p.fromFarm);
}

// ---------------------------------------------------------------- mint (issue #19)
TEST(mint, cambia_el_caracter_y_se_gasta) {
  Pet p;
  makePet(p, 4);
  p.nature = NAT_TIDY;
  p.bag[ITEM_MINT] = 1;
  CHECK(p.useMint());
  CHECK(p.nature != NAT_TIDY);
  CHECK(p.nature < NAT_COUNT);
  CHECK_EQ(p.bag[ITEM_MINT], (uint16_t)0);
  uint8_t ahora = p.nature;
  CHECK_MSG(!p.useMint(), "without mint it does nothing");
  CHECK_EQ(p.nature, ahora);
}

TEST(mint, nunca_el_mismo_y_salen_todos_los_demas) {
  Pet p;
  makePet(p, 4);
  for (uint8_t de = 0; de < NAT_COUNT; de++) {
    std::set<uint8_t> vistos;
    for (int k = 0; k < 200; k++) {
      p.nature = de;
      p.bag[ITEM_MINT] = 1;
      CHECK(p.useMint());
      CHECK_MSG(p.nature != de && p.nature < NAT_COUNT, std::to_string(de) + " -> " + std::to_string(p.nature));
      vistos.insert(p.nature);
    }
    CHECK_EQ((int)vistos.size(), (int)NAT_COUNT - 1);
  }
  p.nature = 7;  // out of range (shouldn't happen): a valid one comes out
  p.bag[ITEM_MINT] = 1;
  CHECK(p.useMint());
  CHECK(p.nature < NAT_COUNT);
}

TEST(mint, dormido_tambien_vale) {  // it isn't food
  Pet p;
  makePet(p, 4);
  p.toggleLight();
  CHECK(p.sleeping);
  p.bag[ITEM_MINT] = 1;
  CHECK(p.useMint());
  CHECK_EQ(p.bag[ITEM_MINT], (uint16_t)0);
}

TEST(mint, con_huevo_sin_compañero_o_en_la_despedida_no_se_gasta) {
  mockNvsReset();
  Pet p;
  p.begin();  // the egg from the start
  CHECK(p.isEgg());
  p.bag[ITEM_MINT] = 1;
  CHECK(!p.useMint());
  CHECK_EQ(p.bag[ITEM_MINT], (uint16_t)1);
  Pet h;
  dejarHueco(h);
  CHECK(h.vacant);
  h.bag[ITEM_MINT] = 1;
  uint8_t antes = h.nature;
  CHECK(!h.useMint());
  CHECK_EQ(h.bag[ITEM_MINT], (uint16_t)1);
  CHECK_EQ(h.nature, antes);
  Pet c;
  makePet(c, 4);
  c.startCollect();
  CHECK(c.ceremony != CER_NONE);
  c.bag[ITEM_MINT] = 1;
  CHECK(!c.useMint());
  CHECK_EQ(c.bag[ITEM_MINT], (uint16_t)1);
  CHECK_EQ(c.nature, (uint8_t)NAT_EASY);
}

TEST(mint, la_menta_y_el_caracter_nuevo_se_guardan) {
  Pet p;
  makePet(p, 4);
  p.points = 120;
  CHECK(p.buy(ITEM_MINT));
  CHECK(p.buy(ITEM_MINT));
  CHECK(p.useMint());
  Pet b;
  b.begin();  // same "NVS": simulates a reboot
  CHECK_EQ(b.bag[ITEM_MINT], (uint16_t)1);
  CHECK_EQ(b.points, (int32_t)20);
  CHECK_EQ(b.nature, p.nature);
  CHECK(b.nature != NAT_EASY);
}

// a bag saved before the mint (20 items) is still read: what's missing, at 0
TEST(mint, una_mochila_vieja_mas_corta_se_lee) {
  Pet p;
  makePet(p, 4);
  uint16_t vieja[ITEM_MINT] = {};
  vieja[ITEM_CANDY] = 3;
  vieja[ITEM_POTION_END] = 2;
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.putBytes("bag", vieja, sizeof(vieja));
  pr.end();
  Pet b;
  b.begin();
  CHECK_EQ(b.bag[ITEM_CANDY], (uint16_t)3);
  CHECK_EQ(b.bag[ITEM_POTION_END], (uint16_t)2);
  CHECK_EQ(b.bag[ITEM_MINT], (uint16_t)0);
}

TEST(farm, con_un_huevo_no_se_saca_de_la_granja) {
  Pet p;
  dejarHueco(p);
  p.bag[ITEM_EGG_COMMON] = 1;
  CHECK(p.hatchEgg(EGG_COMMON));
  CHECK(p.isEgg());
  CHECK(!p.canTakeFromFarm());
  Pet q;
  makePet(q, 4);
  CHECK(q.canTakeFromFarm());  // with a companion: swapped for it
}

// ---------------------------------------------------------------- favourites (issue #17)
TEST(farm, el_corazon_se_pone_y_se_quita_por_especie) {
  Pet p;
  makePet(p, 4);
  p.flushSave();
  CHECK(!p.isFav(25));
  p.setFav(25, true);
  CHECK(p.isFav(25));
  CHECK(!p.isFav(24));
  CHECK(!p.isFav(26));
  CHECK(!p.inFarm(25));  // it isn't the same as being on the farm
  CHECK_MSG(p.savePending(), "it's saved when due");
  p.setFav(PET_DEX_MAX, true);
  p.setFav(25, false);
  CHECK(!p.isFav(25));
  CHECK(p.isFav(PET_DEX_MAX));
  p.flushSave();
  p.setFav(0, true);  // outside 1..PET_DEX_MAX: does nothing
  p.setFav(-1, true);
  p.setFav(PET_DEX_MAX + 1, true);
  CHECK(!p.isFav(0));
  CHECK(!p.isFav(-1));
  CHECK(!p.isFav(PET_DEX_MAX + 1));
  CHECK(!p.savePending());
  int n = 0;
  for (int d = 1; d <= PET_DEX_MAX; d++) n += p.isFav(d);
  CHECK_EQ(n, 1);
}

TEST(save, los_favoritos_sobreviven_a_un_reinicio) {
  Pet g;
  makePet(g, 25);
  PetRec r;
  g.exportRec(r);
  Pet a;
  makePet(a, 4);
  a.setFav(25, true);
  a.setFav(PET_DEX_MAX, true);
  a.importRec(r);  // taking one out of the farm (and saving) doesn't touch them: they're per species
  CHECK(a.isFav(25));
  a.setFav(1, true);
  a.flushSave();
  Pet b;
  b.begin();  // same "NVS": simulates a reboot
  CHECK(b.isFav(1));
  CHECK(b.isFav(25));
  CHECK(b.isFav(PET_DEX_MAX));
  CHECK(!b.isFav(4));
}

TEST(farm, al_elegir_los_favoritos_van_primero_cada_uno_en_su_orden) {
  Pet p;
  makePet(p, 4);
  const int16_t dex[6] = { 150, 4, 7, 25, 1, 133 };  // the list's order, not the pokedex's
  p.setFav(7, true);
  p.setFav(150, true);
  p.setFav(1, true);
  p.setFav(9, true);  // a favourite that isn't in the list: doesn't count
  int order[6];
  CHECK_EQ(favFirst(p, dex, 6, order), 6);
  const int want[6] = { 0, 2, 4, 1, 3, 5 };
  for (int i = 0; i < 6; i++) CHECK_EQ(order[i], want[i]);
}

TEST(farm, sin_favoritos_el_orden_no_cambia) {
  Pet p;
  makePet(p, 4);
  const int16_t dex[5] = { 1, 4, 7, 25, 133 };
  int order[5];
  CHECK_EQ(favFirst(p, dex, 5, order), 5);
  for (int i = 0; i < 5; i++) CHECK_EQ(order[i], i);
  for (int i = 0; i < 5; i++) p.setFav(dex[i], true);  // all favourites: not either
  CHECK_EQ(favFirst(p, dex, 5, order), 5);
  for (int i = 0; i < 5; i++) CHECK_EQ(order[i], i);
  CHECK_EQ(favFirst(p, dex, 0, order), 0);
}

TEST(egg, con_compañero_no_se_abren_huevos) {
  Pet p;
  makePet(p, 4);
  p.bag[ITEM_EGG_COMMON] = 1;
  CHECK(!p.hatchEgg(EGG_COMMON));
  CHECK_EQ(p.bag[ITEM_EGG_COMMON], (uint16_t)1);
}

TEST(egg, apagado_el_hueco_no_eclosiona) {
  Pet p;
  dejarHueco(p);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 86400);
  CHECK(p.vacant);
}

TEST(egg, sacar_de_la_granja_ocupa_el_hueco) {
  Pet a;
  makePet(a, 25);
  PetRec r;
  a.exportRec(r);
  Pet p;
  dejarHueco(p);
  p.importRec(r);
  CHECK(!p.vacant);
  CHECK_EQ(p.speciesId, (int16_t)25);
}

// probability of each egg type, no bonus (streak 0, bond 0, no farewell)
static void tiradas(uint8_t kind, int registradas, double &raro, double &leg) {
  Pet p;
  makePet(p, 4);
  memset(p.dexReg, 0, sizeof(p.dexReg));
  for (int d = 1; d <= registradas; d++) p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
  p.streak = 0;
  p.bond = 0;
  p.lastEnd = CER_NONE;
  int nr = 0, nl = 0, N = 6000;
  for (int i = 0; i < N; i++) {
    randomSeed(i * 2654435761u + kind);
    uint8_t r = DEX_TBL[p.pickEggSpecies(kind)].rarity;
    if (r == R_RARO) nr++;
    if (r == R_LEGENDARIO) nl++;
  }
  raro = 100.0 * nr / N;
  leg = 100.0 * nl / N;
}

TEST(egg, cada_tipo_de_huevo_tiene_su_probabilidad) {
  for (uint8_t k = 0; k < EGG_BASIC; k++) {  // the shop ones (water and fossil: test_pet "fun")
    double raro, leg;
    tiradas(k, 30, raro, leg);
    char msg[96];
    snprintf(msg, sizeof(msg), "egg %d: rare %.1f%% (expected %d), legendary %.1f%% (expected %d)",
             k, raro, EGG_RARE_PCT[k], leg, EGG_LEG_PCT[k]);
    CHECK_MSG(raro > EGG_RARE_PCT[k] - 2.5 && raro < EGG_RARE_PCT[k] + 2.5, msg);
    CHECK_MSG(leg > EGG_LEG_PCT[k] - 1.5 && leg < EGG_LEG_PCT[k] + 1.5, msg);
  }
  CHECK_EQ(EGG_RARE_PCT[EGG_COMMON], (uint8_t)10);
  CHECK_EQ(EGG_RARE_PCT[EGG_RARE], (uint8_t)20);
  CHECK_EQ(EGG_RARE_PCT[EGG_LEGEND], (uint8_t)30);
  CHECK_EQ(EGG_LEG_PCT[EGG_COMMON], (uint8_t)3);
  CHECK_EQ(EGG_LEG_PCT[EGG_RARE], (uint8_t)6);
  CHECK_EQ(EGG_LEG_PCT[EGG_LEGEND], (uint8_t)10);
}

TEST(egg, el_huevo_comun_no_da_legendarios_hasta_25_registradas) {
  double raro, leg;
  tiradas(EGG_COMMON, 10, raro, leg);
  CHECK_EQ(leg, 0.0);
  tiradas(EGG_LEGEND, 10, raro, leg);
  CHECK_MSG(leg > 5.0, "the legendary egg can, even with few registered");
}

TEST(egg, el_amuleto_shiny_se_gasta_y_multiplica_el_shiny) {
  int conAmuleto = 0, sin = 0, N = 3000;
  for (int i = 0; i < N; i++) {
    Pet p;
    makePet(p, 4);
    p.streak = 0; p.bond = 0; p.lastEnd = CER_NONE;
    randomSeed(i * 7 + 1);
    p.bag[ITEM_SHINY_CHARM] = 1;
    p.newEgg();
    CHECK_EQ(p.bag[ITEM_SHINY_CHARM], (uint16_t)0);
    p.eggTap(); p.eggTap(); p.eggTap();
    if (p.shiny) conAmuleto++;
    randomSeed(i * 7 + 1);
    p.newEgg();
    p.eggTap(); p.eggTap(); p.eggTap();
    if (p.shiny) sin++;
  }
  // 1/48 without the charm (~2%), 1/12 with it (~8%)
  CHECK_MSG(sin * 100 / N <= 4, "without the charm ~2%");
  CHECK_MSG(conAmuleto * 100 / N >= 6, "with the charm ~8%");
}

// ---------------------------------------------------------------- pokedex
TEST(dexreg, bitmap_cubre_toda_la_pokedex) {
  Pet p;
  makePet(p, 4);
  memset(p.dexReg, 0, sizeof(p.dexReg));
  CHECK_EQ(p.registeredCount(), (uint16_t)0);
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
    CHECK(p.isRegistered(d));
  }
  CHECK_EQ(p.registeredCount(), (uint16_t)DEX_COUNT);
}

TEST(dexreg, fuera_de_rango_no_esta_registrado) {
  Pet p;
  makePet(p, 4);
  memset(p.dexReg, 0xFF, sizeof(p.dexReg));
  CHECK(!p.isRegistered(0));
  CHECK(!p.isRegistered(-1));
  CHECK(!p.isRegistered(DEX_COUNT + 1));
  CHECK(!p.isRegistered(32767));
  CHECK_EQ(p.registeredCount(), (uint16_t)DEX_COUNT);
}

TEST(dexreg, linea_incompleta_se_detecta) {
  Pet p;
  makePet(p, 1);  // BULBASAUR -> IVYSAUR -> VENUSAUR
  CHECK(p.lineHasUnregistered(1));
  p.dexReg[(2 - 1) >> 3] |= (uint8_t)(1 << ((2 - 1) & 7));
  p.dexReg[(3 - 1) >> 3] |= (uint8_t)(1 << ((3 - 1) & 7));
  CHECK_MSG(!p.lineHasUnregistered(1), "line 1-2-3 complete");
}

TEST(dexreg, la_rama_de_eevee_cuenta_las_ocho) {
  Pet p;
  makePet(p, 133);  // EEVEE
  CHECK(p.lineHasUnregistered(133));
  for (int16_t d : { 134, 135, 136, 196, 197, 470, 471 })
    p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
  CHECK_MSG(p.lineHasUnregistered(133), "SYLVEON (700) missing");
  p.dexReg[(700 - 1) >> 3] |= (uint8_t)(1 << ((700 - 1) & 7));
  CHECK(!p.lineHasUnregistered(133));
}

TEST(dexreg, una_rama_con_su_propia_evolucion_cuenta_entera) {
  Pet p;
  makePet(p, 265);  // WURMPLE -> SILCOON -> BEAUTIFLY / CASCOON -> DUSTOX
  for (int16_t d : { 265, 266, 267, 268 })
    p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
  CHECK_MSG(p.lineHasUnregistered(265), "DUSTOX (269) missing");
  p.dexReg[(269 - 1) >> 3] |= (uint8_t)(1 << ((269 - 1) & 7));
  CHECK(!p.lineHasUnregistered(265));
}

TEST(egg, el_sorteo_siempre_da_una_especie_valida) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 400; i++) {
    randomSeed(i * 7919 + 1);
    int16_t d = p.pickEggSpecies();
    CHECK_RANGE(d, (int16_t)1, (int16_t)DEX_COUNT);
    CHECK_MSG(DEX_TBL[d].rarity != R_EVO, "an evolved form never hatches from an egg");
    CHECK_MSG(DEX_TBL[d].rarity != R_NONE, "a species without a sprite never hatches from an egg");
  }
}

TEST(egg, el_primer_huevo_es_un_inicial_clasico) {
  for (int seed = 1; seed <= 20; seed++) {
    randomSeed(seed);
    mockNvsReset();
    Pet p;
    p.begin();
    int16_t d = p.pickEggSpecies();
    bool classic = false;
    for (int i = 0; i < NUM_CLASSIC_DEX; i++)
      if (CLASSIC_DEX[i] == d) classic = true;
    CHECK_MSG(classic, "with no pokedex, only classic starters come out");
  }
}

TEST(egg, una_escapada_castiga_la_rareza) {
  Pet p;
  makePet(p, 4);
  p.lastEnd = CER_RUNAWAY;
  for (int seed = 1; seed <= 60; seed++) {
    randomSeed(seed);
    int16_t d = p.pickEggSpecies();
    CHECK_MSG(DEX_TBL[d].rarity == R_COMUN, "after running away only common ones come out");
  }
}

// ---------------------------------------------------------------- streak
TEST(streak, el_primer_cuidado_del_dia_suma) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
  CHECK_EQ(p.bestStreak, (uint16_t)1);
  p.caress();
  CHECK_MSG(p.streak == 1, "the second care of the same day doesn't add up");
  p.setClock(101u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)2);
}

TEST(streak, un_dia_perdido_reinicia) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  p.setClock(101u * 86400);
  p.caress();
  p.setClock(105u * 86400);  // gap of days
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
  CHECK_MSG(p.bestStreak == 2, "the streak record is kept");
}

TEST(streak, la_hora_que_vuelve_atras_un_dia_no_reinicia) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  p.setClock(101u * 86400 + 60);  // the clock was fast: it was already "tomorrow" at 00:01
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)2);
  p.setClock(101u * 86400 - 60);  // NTP corrects it: it's yesterday again, 23:59
  p.caress();
  CHECK_MSG(p.streak == 2, "a day back doesn't count as a gap: the streak continues");
  p.setClock(102u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)3);
}

TEST(streak, la_hora_muy_atras_si_reinicia) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  p.setClock(90u * 86400);  // ten days back: the clock was wrong, it starts over
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
}

TEST(streak, sin_reloj_no_hay_racha) {
  Pet p;
  makePet(p, 4);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)0);
}

TEST(streak, celebra_los_hitos) {
  Pet p;
  makePet(p, 4);
  for (uint32_t d = 100; d < 103; d++) {
    p.setClock(d * 86400);
    p.caress();
  }
  CHECK_EQ(p.streak, (uint16_t)3);
  CHECK_MSG(p.showMilestone(), "3-day milestone celebrated");
  CHECK_EQ(p.lastMilestone, (uint16_t)3);
}

TEST(bonus, racha_y_vinculo_mejoran_el_huevo) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.careBonus(), 0);
  p.streak = 30;
  p.bond = 100;
  CHECK_EQ(p.careBonus(), 14);
  p.streak = 300;  // the streak is capped at 30
  CHECK_EQ(p.careBonus(), 14);
}

// ---------------------------------------------------------------- medals
TEST(medals, nivel_10_da_medalla) {
  Pet p;
  makePet(p, 4);
  CHECK(!p.hasMedal(MED_LV10));
  p.ageMinutes = ageForLevel(4, 0, 10) - 1;
  advance(p, 1);
  CHECK(p.hasMedal(MED_LV10));
  CHECK(p.showMedal());
}

// with the new (slower) level the level ones are 10, 20 and 30
TEST(medals, nivel_20_y_30_dan_medalla) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100, 100);
  p.ageMinutes = ageForLevel(4, 0, 20) - 1;
  advance(p, 1);
  CHECK(p.hasMedal(MED_LV20));
  CHECK(!p.hasMedal(MED_LV30));
  p.ageMinutes = ageForLevel(4, 0, 30) - 1;
  setStats(p, 100, 100, 100, 100);
  advance(p, 1);
  CHECK(p.hasMedal(MED_LV30));
}

// not overweight, level 5 and zero care mistakes
TEST(medals, en_forma_llega_al_nivel_5) {
  Pet p;
  makePet(p, 4);
  p.weight = 0;
  p.ageMinutes = ageForLevel(4, 0, 5) - 1;
  advance(p, 1);
  CHECK(p.hasMedal(MED_FIT));
  CHECK_EQ(p.totalMedals, (uint16_t)1);

  Pet q;
  makePet(q, 4);
  q.careMistakes = 1;   // one care mistake leaves it out
  q.ageMinutes = ageForLevel(4, 0, 5) - 1;
  advance(q, 1);
  CHECK(!q.hasMedal(MED_FIT));
}

TEST(medals, cada_medalla_nueva_suma_al_total) {
  Pet p;
  makePet(p, 4);
  p.weight = 0;
  p.ageMinutes = ageForLevel(4, 0, 10) - 1;
  advance(p, 1);  // crosses level 10: MED_LV10 + MED_FIT at once
  CHECK(p.hasMedal(MED_LV10));
  CHECK(p.hasMedal(MED_FIT));
  CHECK_MSG(p.totalMedals == 2, "the total counts each bit earned, not each event");
}

TEST(medals, forma_final_al_nacer) {
  Pet p;
  makePet(p, 143);  // SNORLAX is already a final form
  CHECK(p.hasMedal(MED_FINAL));
  CHECK_EQ(p.totalMedals, (uint16_t)1);
}

TEST(medals, curarse_con_medicina_da_medalla) {
  Pet p;
  makePet(p, 4);
  p.sick = true;
  p.bag[ITEM_MEDICINE] = 1;
  p.giveMedicine();
  CHECK(!p.sick);
  CHECK(p.hasMedal(MED_CURED));
  CHECK(p.showMedal());
}

TEST(medals, legendario_y_shiny_al_nacer) {
  Pet p;
  makePet(p, 150);  // MEWTWO: legendary and final form
  CHECK(p.hasMedal(MED_LEGEND));
  CHECK(p.hasMedal(MED_FINAL));
  Pet q;
  makePet(q, 4);
  CHECK(!q.hasMedal(MED_LEGEND));
  q.shiny = true;
  advance(q, 1);
  CHECK(q.hasMedal(MED_SHINY));
}

TEST(medals, pociones_hasta_50_dan_fuerza_y_velocidad) {
  Pet p;
  makePet(p, 4);
  p.bag[ITEM_POTION_STR] = 10;
  p.bag[ITEM_POTION_SPD] = 9;
  for (int i = 0; i < 10; i++) p.usePotion(ITEM_POTION_STR);
  for (int i = 0; i < 9; i++) p.usePotion(ITEM_POTION_SPD);
  advance(p, 1);
  CHECK_EQ(p.trAtk, (uint8_t)MED_TRAIN_MIN);
  CHECK(p.hasMedal(MED_STRONG));
  CHECK_MSG(!p.hasMedal(MED_SWIFT), "45 speed isn't enough yet");
}

TEST(medals, racha_de_30_dias) {
  Pet p;
  makePet(p, 4);
  p.streak = 29;
  advance(p, 1);
  CHECK(!p.hasMedal(MED_STREAK30));
  p.streak = 30;
  advance(p, 1);
  CHECK(p.hasMedal(MED_STREAK30));
  CHECK(p.hasMedal(MED_STREAK7));
}

TEST(medals, el_ajedrez_da_medallas_al_compañero_presente) {
  Pet p;
  makePet(p, 4);
  p.chessMedals(0, false);  // only losses or draws: nothing
  CHECK(!p.hasMedal(MED_CHESS));
  CHECK(!p.hasMedal(MED_RECORD));
  p.chessMedals(2, false);
  CHECK(p.hasMedal(MED_CHESS));
  CHECK(!p.hasMedal(MED_RECORD));
  p.chessMedals(0, true);
  CHECK(p.hasMedal(MED_RECORD));

  mockNvsReset();
  Pet e;
  e.begin();  // egg: there's no companion to receive it
  e.chessMedals(3, true);
  CHECK_EQ(e.medals, (uint16_t)0);
}

TEST(medals, la_ficha_enseña_15_medallas_sin_el_bit_retirado) {
  uint16_t all = 0;
  for (int i = 0; i < MED_COUNT; i++) {
    uint16_t b = medalBit(i);
    CHECK_MSG(b != MED_RETIRED, "the berry medal is no longer shown");
    CHECK_MSG(!(all & b), "each medal has its own bit");
    all |= b;
  }
  CHECK_EQ(all, (uint16_t)~MED_RETIRED);
}

// the berry one (bit 3) from a previous game or farm is erased
TEST(medals, la_medalla_de_la_baya_vieja_se_borra) {
  Pet a;
  makePet(a, 4);
  a.medals = MED_RETIRED | MED_LV10;
  a.rename("OLD");  // saves
  Pet b;
  b.begin();
  CHECK_EQ(b.medals, (uint16_t)MED_LV10);

  PetRec r;
  a.exportRec(r);
  r.medals = MED_RETIRED | MED_BOND;
  Pet c;
  makePet(c, 7);
  c.importRec(r);
  CHECK_EQ(c.medals, (uint16_t)MED_BOND);
}

TEST(medals, el_total_acumula_entre_crianzas) {
  Pet p;
  makePet(p, 143);
  CHECK_EQ(p.totalMedals, (uint16_t)1);
  p.newEgg();
  p.chooseStarter(128);  // TAUROS, another final form (not legendary)
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK_MSG(p.medals == MED_FINAL, "the individual's medals reset");
  CHECK_MSG(p.totalMedals == 2, "the player's total is kept");
}

// ---------------------------------------------------------------- ceremonies
TEST(ceremony, despedida_solo_en_forma_final_y_a_los_3_dias) {
  Pet p;
  makePet(p, 6);  // CHARIZARD, final form
  p.ageMinutes = FAREWELL_AGE_MIN - 1;
  CHECK(!p.canFarewellNow());
  p.ageMinutes = FAREWELL_AGE_MIN;
  CHECK(p.canFarewellNow());

  Pet q;
  makePet(q, 4);  // CHARMANDER isn't a final form
  q.ageMinutes = FAREWELL_AGE_MIN * 3;
  CHECK(!q.canFarewellNow());
}

TEST(ceremony, la_despedida_deja_el_hueco_sin_huevo) {
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.startFarewell();
  CHECK_EQ(p.ceremony, (uint8_t)CER_FAREWELL);
  CHECK_RANGE(p.ceremonyT(), 0.0f, 1.0f);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.vacant);  // no egg comes out by itself any more: one from the bag has to be opened
  CHECK(p.isEgg());  // isEgg() covers the empty slot: it blocks actions the same
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_FAREWELL);
}

TEST(ceremony, escaparse_pide_una_hora_de_abandono_total) {
  Pet p;
  makePet(p, 4);
  setStats(p, 0, 0, 0, 0);
  CHECK(!p.canRunawayNow());
  advance(p, RUNAWAY_TICKS - 1);
  CHECK(!p.canRunawayNow());
  advance(p, 1);
  CHECK(p.canRunawayNow());
}

TEST(ceremony, un_solo_cuidado_salva_del_abandono) {
  Pet p;
  makePet(p, 4);
  p.dbgRunawayReady();
  CHECK(p.canRunawayNow());
  p.feed();
  advance(p, 1);
  CHECK_MSG(!p.canRunawayNow(), "eating resets the neglect counter");
}

TEST(ceremony, durante_la_ceremonia_no_se_puede_interactuar) {
  Pet p;
  makePet(p, 4);
  setStats(p, 50, 50, 50, 50);
  p.poops = 2;
  p.startRunaway();
  p.feed();
  p.feedCandy();
  p.play();
  p.clean();
  p.caress();
  p.toggleLight();
  CHECK_EQ(p.fullness, (uint8_t)50);
  CHECK_EQ(p.joy, (uint8_t)50);
  CHECK_EQ(p.poops, (uint8_t)2);
  CHECK(!p.sleeping);
}

TEST(ceremony, soltar_marca_el_final_como_liberacion) {
  Pet p;
  makePet(p, 4);
  p.release();
  CHECK_EQ(p.ceremony, (uint8_t)CER_RELEASE);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_RELEASE);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.isEgg());
}

TEST(ceremony, un_huevo_no_se_despide_ni_se_suelta) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.startFarewell();
  p.release();
  p.startRunaway();
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
}

// ---------------------------------------------------------------- offline
// off counts as asleep even if it was awake: it rests and on
// turning on it's still awake
TEST(offline, apagado_duerme_y_recupera_energia) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 20, 100);
  CHECK(!p.sleeping);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 600 * 60);  // 600 minutes off
  CHECK_EQ(p.ageMinutes, (uint32_t)600);
  CHECK_EQ(p.energy, (uint8_t)100);
  CHECK_MSG(p.fullness == 30, "food floor asleep = 30");
  CHECK_MSG(p.joy == 35, "happiness floor asleep = 35");
  CHECK_MSG(p.hygiene == 45, "hygiene floor asleep = 45");
  CHECK_MSG(p.careMistakes == 0, "care mistakes don't pile up while away");
  CHECK_MSG(p.poops == 0, "sleeping it doesn't make a mess");
  CHECK_MSG(!p.sleeping, "on turning on it stays as it was: awake");
}

// screen turned off with the PWR button: it falls asleep, and on turning it on it wakes
TEST(sleep, pantalla_apagada_duerme_y_encendida_despierta) {
  Pet p;
  makePet(p, 4);
  CHECK(!p.sleeping);
  p.screenNap(true);
  CHECK(p.sleeping);
  p.energy = 20;
  advance(p, 5);
  CHECK_EQ(p.energy, (uint8_t)50);  // +6 per minute, as if asleep
  p.screenNap(false);
  CHECK(!p.sleeping);
}

TEST(sleep, si_ya_dormia_sigue_dormido_al_encender) {
  Pet p;
  makePet(p, 4);
  p.toggleLight();  // to sleep with the light
  p.screenNap(true);
  p.screenNap(false);
  CHECK_MSG(p.sleeping, "the player put it to sleep: it doesn't wake by itself");
  Pet q;
  makePet(q, 4);
  q.screenNap(false);  // turning on without having put it to sleep changes nothing
  CHECK(!q.sleeping);
}

// turning off the screen, rebooting (power cut, reflash) and turning on: it has to
// remember it was asleep because of the screen and wake up (before, it stayed asleep
// until someone pressed the light, and without self-care)
TEST(sleep, tras_reiniciar_la_siesta_de_pantalla_tambien_despierta) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = 1000u * 86400 + 15 * 3600;  // 3 in the afternoon
  p.screenNap(true);
  CHECK(p.sleeping);
  Pet q;
  q.begin();
  q.lastSeenEpoch = p.lastSeenEpoch;
  CHECK(q.sleeping);
  q.screenNap(false);  // boots with the screen on
  CHECK_MSG(!q.sleeping, "it was only asleep because the screen was off");
}

TEST(sleep, el_huevo_no_duerme_al_apagar_la_pantalla) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.screenNap(true);
  CHECK(!p.sleeping);
}

TEST(offline, tope_de_dos_semanas) {
  Pet p;
  makePet(p, 4);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 90u * 86400);  // 90 days
  CHECK_EQ(p.ageMinutes, (uint32_t)(14u * 24 * 60));
}

TEST(offline, menos_de_dos_minutos_no_hace_nada) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80, 100);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 90);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  CHECK_EQ(p.fullness, (uint8_t)80);
}

TEST(offline, el_huevo_eclosiona_en_tu_ausencia) {
  Pet p;
  makePet(p, 4);
  p.newEgg();  // there's already a pokedex: it doesn't ask for a starter
  CHECK(!p.awaitingStarter());
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 600);  // 10 minutes
  CHECK(!p.isEgg());
  CHECK_RANGE(p.speciesId, (int16_t)1, (int16_t)DEX_COUNT);
}

TEST(offline, durmiendo_se_descansa_tambien_apagado) {
  Pet p;
  makePet(p, 4);
  setStats(p, 90, 90, 20, 90);
  p.toggleLight();
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 120 * 60);
  CHECK_EQ(p.energy, (uint8_t)100);
  CHECK_MSG(p.fullness >= 30, "sleep floors offline too");
  CHECK_MSG(p.poops == 0, "sleeping it doesn't make a mess");
}

TEST(offline, sin_reloj_no_se_aplica_nada) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80, 100);
  p.syncClock(0);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  CHECK_EQ(p.fullness, (uint8_t)80);
}

// ---------------------------------------------------------------- saving
TEST(save, el_estado_sobrevive_a_un_reinicio) {
  Pet a;
  makePet(a, 25);  // PIKACHU
  a.ageMinutes = 1234;
  a.streak = 9;
  a.bestStreak = 11;
  a.bond = 44;
  a.trAtk = 17;
  a.weight = 33;
  a.rename("SPARKY");  // rename persists the whole state

  Pet b;
  b.begin();  // same "NVS": simulates a reboot
  CHECK_EQ(b.speciesId, (int16_t)25);
  CHECK_EQ(b.ageMinutes, (uint32_t)1234);
  CHECK_EQ(b.streak, (uint16_t)9);
  CHECK_EQ(b.bestStreak, (uint16_t)11);
  CHECK_EQ(b.bond, (uint8_t)44);
  CHECK_EQ(b.trAtk, (uint8_t)17);
  CHECK_EQ(b.weight, (uint8_t)33);
  CHECK_STREQ(b.nick, "SPARKY");
  CHECK(b.isRegistered(25));
  CHECK(!b.awaitingStarter());
}

TEST(save, el_apodo_se_recorta_a_11_caracteres) {
  Pet p;
  makePet(p, 4);
  p.rename("A-VERY-LONG-NAME-THAT-WONT-FIT");
  CHECK_EQ((int)strlen(p.nick), 11);
  CHECK_STREQ(p.nick, "A-VERY-LONG");
}

TEST(save, borrado_de_fabrica_deja_todo_como_nuevo) {
  Pet a;
  makePet(a, 4);
  a.factoryReset();
  Pet b;
  b.begin();
  CHECK(b.isEgg());
  CHECK(b.awaitingStarter());
  CHECK_EQ(b.registeredCount(), (uint16_t)0);
}

TEST(save, a_new_game_keeps_the_device_settings) {
  Pet a;
  makePet(a, 4);
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang2", 2);
  p.putBool("snd", false);
  p.putBool("h12", true);
  p.putUChar("bri", 1);
  p.end();
  CHECK(a.eraseSave());
  Pet b;
  b.begin();
  CHECK(b.isEgg());
  CHECK(b.awaitingStarter());
  CHECK_EQ(b.registeredCount(), (uint16_t)0);
  p.begin("tamapoke", true);
  CHECK_EQ(p.getUChar("lang2", 9), (uint8_t)2);
  CHECK(!p.getBool("snd", true));
  CHECK(p.getBool("h12", false));
  CHECK_EQ(p.getUChar("bri", 9), (uint8_t)1);
  CHECK(!p.isKey("vol"));  // it was never set: not invented
  p.end();
}

TEST(save, el_autoguardado_se_marca_y_se_vuelca) {
  Pet p;
  makePet(p, 4);
  CHECK(!p.savePending());
  advance(p, 5);
  CHECK_MSG(p.savePending(), "every 5 ticks a save is left pending");
  p.flushSave();
  CHECK(!p.savePending());
}

// ---------------------------------------------------------------- regions
// registers all of Kanto except `falta` (as if they had been raised before)
static void casiKanto(Pet &p, int16_t falta) {
  for (int d = 1; d <= 151; d++)
    if (d != falta) p.dexReg[(d - 1) >> 3] |= (1 << ((d - 1) & 7));
}

TEST(region, completar_kanto_da_puntos_y_un_huevo_shiny_legendario) {
  mockNvsReset();
  mockSetMillis(0);
  Pet p;
  p.begin();
  casiKanto(p, 4);
  p.chooseStarter(4);
  int32_t antes = p.points;
  p.eggTap(); p.eggTap(); p.eggTap();  // CHARMANDER hatches: the last one missing
  CHECK(p.regionDone & 1);
  CHECK(p.regionEggs & 1);
  CHECK_EQ(p.points, antes + REGION_REWARD_PTS);
  CHECK_EQ(p.regionJustDone, (uint8_t)1);
  CHECK(p.showRegionDone());

  // with no companion it opens: a Kanto legendary and shiny
  p.startCollect();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.vacant);
  CHECK(p.hatchRegionEgg());
  CHECK(!(p.regionEggs & 1));
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK_RANGE(p.speciesId, (int16_t)1, (int16_t)151);
  CHECK_EQ(DEX_TBL[p.speciesId].rarity, (uint8_t)R_LEGENDARIO);
  CHECK(p.shiny);
}

TEST(region, solo_se_premia_una_vez) {
  mockNvsReset();
  mockSetMillis(0);
  Pet p;
  p.begin();
  casiKanto(p, 4);
  p.chooseStarter(4);
  p.eggTap(); p.eggTap(); p.eggTap();
  int32_t pts = p.points;
  p.checkRegionOf(4);
  CHECK_EQ(p.points, pts);
}

TEST(region, incompleta_no_premia_y_con_compañero_no_se_abre) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.regionDone, (uint16_t)0);
  p.regionEggs = 1;
  CHECK_MSG(!p.hatchRegionEgg(), "there's a companion: the egg waits in the bag");
  CHECK_EQ(p.regionEggs, (uint16_t)1);
}

TEST(region, el_huevo_de_region_respeta_la_granja_y_no_gasta_el_amuleto) {
  mockNvsReset();
  mockSetMillis(0);
  Pet p;
  p.begin();
  // Kanto's 5 legendaries on the farm: one from outside Kanto comes out
  for (int d : { 144, 145, 146, 150, 151 }) p.farmReg[(d - 1) >> 3] |= (1 << ((d - 1) & 7));
  p.chooseStarter(1);
  p.eggTap(); p.eggTap(); p.eggTap();
  p.startCollect();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  p.regionEggs = 1;
  p.bag[ITEM_SHINY_CHARM] = 1;
  CHECK(p.hatchRegionEgg());
  CHECK_EQ(p.bag[ITEM_SHINY_CHARM], (uint16_t)1);
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK(!p.inFarm(p.speciesId));
  CHECK_EQ(DEX_TBL[p.speciesId].rarity, (uint8_t)R_LEGENDARIO);
}

TEST(region, se_guarda) {
  Pet a;
  makePet(a, 4);
  a.regionDone = 0x5;
  a.regionEggs = 0x4;
  a.rename("X");
  Pet b;
  b.begin();
  CHECK_EQ(b.regionDone, (uint16_t)0x5);
  CHECK_EQ(b.regionEggs, (uint16_t)0x4);
}

// ---------------------------------------------------------------- outside weather
// 10 min awake with weather `pw`: same seed on each pass, so the
// random poops come out the same and only the weather's effect changes
static uint8_t tras10min(int16_t dex, uint8_t pw, bool energia) {
  Pet p;
  makePet(p, dex);
  p.setWeather(pw);
  setStats(p, 90, 60, 60, 90);
  p.ageMinutes = 100;  // goes through 105 and 110 (every 5 min)
  randomSeed(1234);
  advance(p, 10);
  return energia ? p.energy : p.joy;
}

TEST(weather, la_lluvia_alegra_al_de_agua_y_disgusta_al_de_fuego) {
  Pet agua;
  makePet(agua, 7);  // SQUIRTLE (beach)
  agua.setWeather(PW_RAIN);
  CHECK_EQ(agua.weatherFeel(), (int8_t)1);
  Pet fuego;
  makePet(fuego, 4);  // CHARMANDER (volcano)
  fuego.setWeather(PW_RAIN);
  CHECK_EQ(fuego.weatherFeel(), (int8_t)-1);
  CHECK_EQ(tras10min(7, PW_RAIN, false), (uint8_t)(tras10min(7, PW_NONE, false) + 2));
  CHECK_EQ(tras10min(4, PW_RAIN, false), (uint8_t)(tras10min(4, PW_NONE, false) - 2));
}

TEST(weather, la_nieve_da_frio_salvo_a_los_de_hielo) {
  Pet p;
  makePet(p, 1);  // BULBASAUR
  p.setWeather(PW_SNOW);
  CHECK(p.feelsCold());
  CHECK_EQ(tras10min(1, PW_SNOW, true), (uint8_t)(tras10min(1, PW_NONE, true) - 2));
  Pet hielo;
  makePet(hielo, 144);  // ARTICUNO (snow)
  hielo.setWeather(PW_SNOW);
  CHECK(!hielo.feelsCold());
  CHECK_EQ(hielo.weatherFeel(), (int8_t)1);
}

TEST(weather, el_sol_anima_a_los_de_planta_y_sin_dato_no_pasa_nada) {
  Pet p;
  makePet(p, 1);
  p.setWeather(PW_SUN);
  CHECK_EQ(p.weatherFeel(), (int8_t)1);
  p.setWeather(PW_NONE);
  CHECK_EQ(p.weatherFeel(), (int8_t)0);
  Pet q;
  makePet(q, 4);
  q.setWeather(PW_SUN);
  CHECK_EQ(q.weatherFeel(), (int8_t)0);
}

// ---------------------------------------------------------------- steps
TEST(steps, un_punto_cada_mil_hasta_cinco_al_dia) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = 1000u * 86400 + 3600;
  int32_t base = p.points;
  p.addSteps(999);
  CHECK_EQ(p.points, base);
  p.addSteps(1);
  CHECK_EQ(p.points, base + 1);
  p.addSteps(8999);
  CHECK_EQ(p.stepsToday, (uint32_t)9999);
  CHECK_EQ(p.points, base + STEP_PTS_MAX);
  p.addSteps(1);  // 10000: the ten thousand reward, as well
  CHECK_EQ(p.points, base + STEP_PTS_MAX + STEP_BONUS_PTS);
  // new day: counts again
  p.lastSeenEpoch += 86400;
  p.addSteps(1500);
  CHECK_EQ(p.stepsToday, (uint32_t)1500);
  CHECK_EQ(p.points, base + STEP_PTS_MAX + STEP_BONUS_PTS + 1);
}

TEST(steps, el_premio_de_diez_mil_es_una_vez_al_dia_y_se_avisa_una_vez) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = 1000u * 86400 + 3600;
  int32_t base = p.points;
  p.addSteps(STEP_BONUS_AT + 3000);
  CHECK_EQ(p.points, base + STEP_PTS_MAX + STEP_BONUS_PTS);
  CHECK(p.takeStepBonus());
  CHECK(!p.takeStepBonus());
  p.addSteps(20000);  // more steps the same day: nothing more
  CHECK_EQ(p.points, base + STEP_PTS_MAX + STEP_BONUS_PTS);
  CHECK(!p.takeStepBonus());
  p.lastSeenEpoch += 86400;  // another day, another reward
  p.addSteps(STEP_BONUS_AT);
  CHECK_EQ(p.points, base + 2 * (STEP_PTS_MAX + STEP_BONUS_PTS));
}

TEST(steps, los_del_movil_solo_cuentan_lo_que_pasen_de_la_placa) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = 1000u * 86400 + 3600;
  int32_t base = p.points;
  p.addSteps(4000);              // the board counted 4000
  p.phoneSteps(3000);            // the phone fewer: nothing changes
  CHECK_EQ(p.stepsToday, (uint32_t)4000);
  CHECK_EQ(p.points, base + 4);
  p.phoneSteps(10500);           // the phone more: today it's 10500, without counting twice
  CHECK_EQ(p.stepsToday, (uint32_t)10500);
  CHECK_EQ(p.points, base + STEP_PTS_MAX + STEP_BONUS_PTS);
  p.phoneSteps(10500);           // the same send again: nothing
  CHECK_EQ(p.points, base + STEP_PTS_MAX + STEP_BONUS_PTS);
}

TEST(steps, el_paseo_alegra_una_vez_al_dia) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = 1000u * 86400;
  p.joy = 50;
  p.addSteps(STEP_JOY_AT - 1);
  CHECK_EQ(p.joy, (uint8_t)50);
  p.addSteps(1);
  CHECK_EQ(p.joy, (uint8_t)65);
  p.addSteps(5000);
  CHECK_EQ(p.joy, (uint8_t)65);
}

TEST(steps, se_guardan) {
  Pet a;
  makePet(a, 4);
  a.lastSeenEpoch = 1000u * 86400;
  a.addSteps(2345);
  a.rename("X");
  Pet b;
  b.begin();
  CHECK_EQ(b.stepsToday, (uint32_t)2345);
  CHECK_EQ(b.stepPts, (uint8_t)2);
}

// ---------------------------------------------------------------- mega evolution
TEST(mega, una_piedra_da_un_dia_de_megaevolucion) {
  Pet p;
  makePet(p, 6);  // Charizard: has Mega X
  p.lastSeenEpoch = 1000u * 86400;
  p.bag[ITEM_MEGA_STONE] = 1;
  CHECK(!p.isMega());
  CHECK_EQ((int)p.useMegaStone(), (int)MEGA_OK);
  CHECK(p.isMega());
  CHECK_EQ(p.bag[ITEM_MEGA_STONE], (uint16_t)0);
  bool on = false;
  CHECK(p.takeMegaChange(on));
  CHECK(on);
  CHECK(!p.takeMegaChange(on));
  p.lastSeenEpoch += MEGA_SECONDS - 60;
  advance(p, 1);
  CHECK(p.isMega());  // it still has a minute left
  p.lastSeenEpoch += 60;
  advance(p, 1);
  CHECK(!p.isMega());  // after the day it goes back to its form
  CHECK(p.takeMegaChange(on));
  CHECK(!on);
}

TEST(mega, sin_megaevolucion_o_ya_mega_o_sin_piedra_no_gasta_nada) {
  Pet p;
  makePet(p, 4);  // Charmander: doesn't have one
  p.lastSeenEpoch = 1000u * 86400;
  p.bag[ITEM_MEGA_STONE] = 2;
  CHECK_EQ((int)p.useMegaStone(), (int)MEGA_NO_FORM);
  CHECK_EQ(p.bag[ITEM_MEGA_STONE], (uint16_t)2);

  Pet q;
  makePet(q, 6);
  q.lastSeenEpoch = 1000u * 86400;
  CHECK_EQ((int)q.useMegaStone(), (int)MEGA_NO_STONE);
  q.bag[ITEM_MEGA_STONE] = 2;
  CHECK_EQ((int)q.useMegaStone(), (int)MEGA_OK);
  CHECK_EQ((int)q.useMegaStone(), (int)MEGA_ALREADY);
  CHECK_EQ(q.bag[ITEM_MEGA_STONE], (uint16_t)1);
  q.toggleLight();  // asleep, no
  q.megaUntil = 0;
  CHECK_EQ((int)q.useMegaStone(), (int)MEGA_BUSY);
  CHECK_EQ(q.bag[ITEM_MEGA_STONE], (uint16_t)1);
}

TEST(mega, la_piedra_solo_se_puede_tocar_si_tiene_megaevolucion) {
  Pet p;
  makePet(p, 6);  // Charizard: yes
  CHECK(p.canMega());
  p.vacant = true;  // no companion: no
  CHECK(!p.canMega());
  Pet q;
  makePet(q, 4);  // Charmander: no
  CHECK(!q.canMega());
  mockNvsReset();
  Pet h;
  h.begin();
  h.chooseStarter(6);  // still an egg: no
  CHECK(h.isEgg());
  CHECK(!h.canMega());
}

TEST(mega, la_megaevolucion_vuelve_con_el_mismo_individuo) {
  Pet p;
  makePet(p, 94);
  p.lastSeenEpoch = 1000u * 86400;
  p.bag[ITEM_MEGA_STONE] = 1;
  CHECK_EQ((int)p.useMegaStone(), (int)MEGA_OK);
  uint32_t hasta = p.megaUntil;
  bool on;
  CHECK(p.takeMegaChange(on));
  PetRec gengar;
  p.exportRec(gengar);
  CHECK_EQ(gengar.ver, (uint8_t)5);
  CHECK_EQ(gengar.megaUntil, hasta);

  Pet otro;
  makePet(otro, 7);
  PetRec r;
  otro.exportRec(r);
  CHECK_EQ(r.megaUntil, (uint32_t)0);
  p.importRec(r);  // another one comes out of the farm
  CHECK(!p.isMega());
  p.lastSeenEpoch += 5 * 60;
  p.importRec(gengar);
  CHECK(p.isMega());
  CHECK_EQ(p.megaUntil, hasta);
  CHECK(!p.takeMegaChange(on));
}

TEST(mega, caduca_en_la_granja_al_cumplirse_el_dia) {
  Pet p;
  makePet(p, 94);
  p.lastSeenEpoch = 1000u * 86400;
  p.bag[ITEM_MEGA_STONE] = 1;
  CHECK_EQ((int)p.useMegaStone(), (int)MEGA_OK);
  PetRec r;
  p.exportRec(r);
  p.lastSeenEpoch += MEGA_SECONDS;
  PetRec caducado;
  p.exportRec(caducado);
  CHECK_EQ(caducado.megaUntil, (uint32_t)0);
  p.importRec(r);
  CHECK(!p.isMega());
  CHECK_EQ(p.megaUntil, (uint32_t)0);
}

TEST(mega, la_ficha_requiere_version_plazo_y_especie_con_mega) {
  PetRec r = {};
  r.ver = 5;
  r.speciesId = 94;
  r.megaUntil = 1000;
  CHECK(recIsMega(r, 999));
  CHECK(!recIsMega(r, 1000));
  CHECK(!recIsMega(r, 1001));
  r.ver = 4;
  CHECK(!recIsMega(r, 999));
  r.ver = 5;
  r.speciesId = 7;
  CHECK(!recIsMega(r, 999));
  r.speciesId = 94;
  r.megaUntil = 0;
  CHECK(!recIsMega(r, 999));
}

TEST(mega, la_piedra_de_las_pruebas_es_una_al_dia_y_se_guarda) {
  Pet p;
  makePet(p, 6);
  p.lastSeenEpoch = 1000u * 86400;
  CHECK(p.grantSportsStone());
  CHECK(!p.grantSportsStone());  // it already won one today
  CHECK_EQ(p.bag[ITEM_MEGA_STONE], (uint16_t)1);
  CHECK_EQ((int)p.useMegaStone(), (int)MEGA_OK);
  uint32_t hasta = p.megaUntil;
  p.rename("X");  // saves
  Pet b;
  b.begin();
  CHECK_EQ(b.megaUntil, hasta);
  CHECK(!b.grantSportsStone());  // the stone day is saved too
  b.lastSeenEpoch += 86400;
  CHECK(b.grantSportsStone());
  CHECK_EQ(ITEM_PRICE[ITEM_MEGA_STONE], (uint16_t)150);
}

TEST(mega, una_prueba_deportiva_cansa_y_alegra) {
  Pet p;
  makePet(p, 4);
  setStats(p, 60, 50, 60, 60);
  p.sportsDone(true);
  CHECK_EQ(p.energy, (uint8_t)54);
  CHECK_EQ(p.joy, (uint8_t)62);
  p.sportsDone(false);
  CHECK_EQ(p.energy, (uint8_t)48);
  CHECK_EQ(p.joy, (uint8_t)67);
}

// ---------------------------------------------------------------- prizes in the grass
// 2026-11-14 (Saturday) at midday, in days since 1970
static const uint32_t SAB = 20771;

static uint16_t bagTotal(const Pet &p) {
  uint16_t n = 0;
  for (int i = 0; i < ITEM_COUNT; i++) n += p.bag[i];
  return n;
}

TEST(grass, primero_el_del_mes_luego_la_semana_luego_el_dia) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  CHECK_EQ((int)p.grassReady(), (int)GRASS_MONTH);
  GrassPrize g;
  CHECK_EQ((int)p.collectGrass(g), (int)GRASS_MONTH);
  CHECK(g.item == ITEM_EGG_LEGEND || g.item == ITEM_MEGA_STONE || g.item == ITEM_POTION_EVO);
  CHECK_EQ((int)p.grassReady(), (int)GRASS_WEEK);
  CHECK_EQ((int)p.collectGrass(g), (int)GRASS_WEEK);
  CHECK(g.item == ITEM_EGG_RARE || g.item == ITEM_SHINY_CHARM || g.item == ITEM_POTION_END);
  CHECK_EQ((int)p.grassReady(), (int)GRASS_DAY);
  CHECK_EQ((int)p.collectGrass(g), (int)GRASS_DAY);
  CHECK(g.item == ITEM_CANDY || g.item == ITEM_MEDICINE || g.item == ITEM_POTION_STR ||
        g.item == ITEM_POTION_SPD || g.item == ITEM_POTION_END || g.item == ITEM_EGG_COMMON);
  CHECK_EQ((int)p.grassReady(), (int)GRASS_NONE);  // no more today
  CHECK_EQ((int)p.collectGrass(g), (int)GRASS_NONE);
}

// the endurance potion isn't sold: it comes in the grass (the daily one, and the weekly one with
// another potion) and in the leisure expeditions
TEST(grass, la_pocion_de_resistencia_sale_en_la_hierba) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  GrassPrize g;
  bool enDia = false, enSemana = false;
  for (int d = 0; d < 400; d++, p.lastSeenEpoch += 86400) {
    uint8_t t;
    while ((t = p.collectGrass(g)) != GRASS_NONE) {
      if (g.item != ITEM_POTION_END) continue;
      if (t == GRASS_DAY) enDia = true;
      if (t == GRASS_WEEK) {
        enSemana = true;
        CHECK(g.item2 == ITEM_POTION_STR || g.item2 == ITEM_POTION_SPD);
      }
    }
  }
  CHECK(enDia);
  CHECK(enSemana);
  uint8_t acc = 0xFF;
  FunLoot l = questLoot(0.3f, 0.9f, LUCK_NONE, acc);
  CHECK(l.n == 1 && l.item[0] == ITEM_POTION_END);
  acc = 0xFF;
  l = questLoot(0.3f, 0.1f, LUCK_NONE, acc);
  CHECK(l.n == 1 && l.item[0] == ITEM_POTION_STR);
  acc = 0xFF;
  l = questLoot(0.3f, 0.5f, LUCK_NONE, acc);
  CHECK(l.n == 1 && l.item[0] == ITEM_POTION_SPD);
}

TEST(grass, cada_dia_uno_cada_lunes_otro_y_cada_mes_otro) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  GrassPrize g;
  while (p.collectGrass(g)) {}
  p.lastSeenEpoch += 86400;  // Sunday: only the daily one
  CHECK_EQ((int)p.grassReady(), (int)GRASS_DAY);
  p.collectGrass(g);
  p.lastSeenEpoch += 86400;  // Monday: new week
  CHECK_EQ((int)p.grassReady(), (int)GRASS_WEEK);
  while (p.collectGrass(g)) {}
  p.lastSeenEpoch += 17 * 86400;  // December 3 (Thursday): new month
  CHECK_EQ((int)p.grassReady(), (int)GRASS_MONTH);
}

TEST(grass, los_premios_van_a_la_mochila_y_se_guarda_lo_cogido) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  uint16_t antes = bagTotal(p);
  GrassPrize g;
  int cogidos = 0;
  while (p.collectGrass(g)) {
    cogidos++;
    CHECK(g.qty >= 1);
  }
  CHECK_EQ(cogidos, 3);
  CHECK(bagTotal(p) >= antes + 3);
  p.rename("X");  // saves
  Pet b;
  b.begin();
  b.lastSeenEpoch = SAB * 86400 + 50000;
  CHECK_EQ((int)b.grassReady(), (int)GRASS_NONE);  // today's was already taken
  Pet c;
  makePet(c, 4);  // without the time there are no prizes
  c.lastSeenEpoch = 0;
  CHECK_EQ((int)c.grassReady(), (int)GRASS_NONE);
}

// ---------------------------------------------------------------- gyms
TEST(gyms, en_orden_y_solo_en_regiones_abiertas) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  CHECK(p.gymOpen(0, 0));
  CHECK(!p.gymOpen(0, 1));    // the 2nd, after the 1st's badge
  CHECK(!p.gymOpen(1, 0));    // Johto still closed (only Kanto open)
  CHECK(p.startGym(0, 0));
  CHECK(!p.startGym(0, 0));   // once a day
  uint8_t item = 0xFF;
  CHECK(p.winGym(0, 0, item));
  CHECK(p.hasBadge(0, 0));
  CHECK_EQ(item, (uint8_t)0xFF);  // the 1st badge brings no gift
  CHECK(p.gymOpen(0, 1));
  p.lastSeenEpoch += 86400;   // another day: it can be tried again
  CHECK(p.startGym(0, 0));
}

TEST(gyms, regalos_con_las_medallas_y_la_liga) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  uint16_t raros = p.bag[ITEM_EGG_RARE], legend = p.bag[ITEM_EGG_LEGEND];
  uint8_t item;
  for (int k = 0; k < 8; k++) {  // Kanto's 8
    CHECK(p.startGym(0, k));
    CHECK(p.winGym(0, k, item));
  }
  CHECK_EQ((int)p.badgeCount(0), 8);
  CHECK_EQ(p.bag[ITEM_EGG_RARE], (uint16_t)(raros + 3));    // with the 2nd, 4th and 6th
  CHECK_EQ(p.bag[ITEM_EGG_LEGEND], (uint16_t)(legend + 1)); // and the 8th
  CHECK(!p.winGym(0, 3, item));  // repeating one already won: nothing
  CHECK(p.leagueOpen(0));
  CHECK(!p.leagueOpen(1));
  CHECK(p.startLeague(0));
  CHECK(!p.startLeague(0));      // once a day
  uint16_t charm = p.bag[ITEM_SHINY_CHARM];
  CHECK(p.winLeague(0));
  CHECK(p.leagueChampion(0));
  CHECK_EQ(p.bag[ITEM_EGG_LEGEND], (uint16_t)(legend + 2));
  CHECK_EQ(p.bag[ITEM_SHINY_CHARM], (uint16_t)(charm + 1));
  CHECK(!p.winLeague(0));        // champion again: no more gifts
}

TEST(gyms, se_guardan) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  uint8_t item;
  p.startGym(0, 0);
  p.winGym(0, 0, item);
  p.startGym(0, 1);
  p.rename("X");  // saves
  Pet b;
  b.begin();
  b.lastSeenEpoch = SAB * 86400 + 50000;
  CHECK(b.hasBadge(0, 0));
  CHECK(!b.hasBadge(0, 1));
  CHECK(!b.startGym(0, 1));  // today's attempt was saved too
  CHECK_EQ((int)b.totalBadges(), 1);
}

// ---------------------------------------------------------------- leisure
TEST(fun, frutas_tres_al_dia_y_luego_solo_llenan) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.give(ITEM_FRUIT_STA, 5);
  uint8_t a = p.trAtk;
  for (int i = 0; i < 3; i++) CHECK_EQ((int)p.eatFruit(ITEM_FRUIT_STA), (int)FRUIT_UP);
  CHECK_EQ((int)p.trAtk, a + 3 * FRUIT_GAIN);
  CHECK_EQ((int)p.eatFruit(ITEM_FRUIT_STA), (int)FRUIT_FULL);  // the 4th: only fills
  CHECK_EQ((int)p.trAtk, a + 3 * FRUIT_GAIN);
  CHECK_EQ(p.bag[ITEM_FRUIT_STA], (uint16_t)1);
  p.lastSeenEpoch += 86400;  // another day
  CHECK_EQ((int)p.eatFruit(ITEM_FRUIT_STA), (int)FRUIT_UP);
  p.trDef = 100;
  p.give(ITEM_FRUIT_RES, 1);
  CHECK_EQ((int)p.eatFruit(ITEM_FRUIT_RES), (int)FRUIT_MAXED);  // at the max: not used up
  CHECK_EQ(p.bag[ITEM_FRUIT_RES], (uint16_t)1);
}

TEST(fun, los_fragmentos_se_juntan_en_piedras) {
  Pet p;
  makePet(p, 4);
  uint16_t piedras = p.bag[ITEM_MEGA_STONE];
  p.give(ITEM_MEGA_SHARD, 7);
  CHECK_EQ(p.bag[ITEM_MEGA_SHARD], (uint16_t)7);
  p.give(ITEM_MEGA_SHARD, 5);
  CHECK_EQ(p.bag[ITEM_MEGA_SHARD], (uint16_t)2);
  CHECK_EQ(p.bag[ITEM_MEGA_STONE], (uint16_t)(piedras + 1));
  CHECK(!p.buy(ITEM_FRUIT_GOLD));  // the leisure stuff isn't sold
}

TEST(fun, la_suerte_del_ajedrez_es_de_hoy) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  CHECK_EQ((int)p.chessLuck(), (int)LUCK_NONE);
  p.chessMedals(0, false);  // syncs without new games: nothing
  CHECK_EQ((int)p.chessLuck(), (int)LUCK_NONE);
  p.chessPtsTotal += 1;     // one game
  p.chessMedals(0, false);
  CHECK_EQ((int)p.chessLuck(), (int)LUCK_PLAYED);
  p.chessPtsTotal += 11;
  p.chessMedals(1, false);  // and one won
  CHECK_EQ((int)p.chessLuck(), (int)LUCK_WON);
  p.lastSeenEpoch += 86400;  // not tomorrow any more
  CHECK_EQ((int)p.chessLuck(), (int)LUCK_NONE);
}

TEST(fun, huevos_de_agua_y_fosil) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 30; i++) {
    int16_t d = p.pickEggSpecies(EGG_WATER);
    CHECK_EQ((int)typeOf(d), (int)TY_WATER);
    CHECK(d <= 151);  // only Kanto open
    int16_t f = p.pickEggSpecies(EGG_FOSSIL);
    CHECK(f == 138 || f == 140 || f == 142);
  }
  p.release();
  p.update(0);
  p.give(ITEM_EGG_FOSSIL, 1);
  if (p.vacant) {
    CHECK(p.hatchEgg(EGG_FOSSIL));
    CHECK_EQ(p.bag[ITEM_EGG_FOSSIL], (uint16_t)0);
  }
}

TEST(fun, de_expedicion_no_bajan_sus_necesidades) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  setStats(p, 60, 60, 60, 60);
  p.questEnd = p.lastSeenEpoch + 3600;
  p.questDex = p.speciesId;
  advance(p, 30);
  CHECK_EQ((int)p.fullness, 60);
  CHECK_EQ((int)p.joy, 60);
  CHECK_EQ((int)p.hygiene, 60);
  p.lastSeenEpoch = p.questEnd;  // already back: goes down again
  advance(p, 30);
  CHECK(p.fullness < 60);
}

TEST(fun, se_guarda_el_ocio) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.plotAt[1] = p.lastSeenEpoch;
  p.plotWet = 2;
  p.questEnd = p.lastSeenEpoch + 3600;
  p.questDex = p.speciesId;
  p.chessPtsTotal += 3;
  p.chessMedals(1, false);
  p.give(ITEM_PEARL, 2);
  p.rename("X");  // saves
  Pet b;
  b.begin();
  b.lastSeenEpoch = SAB * 86400 + 43300;
  CHECK_EQ(b.plotAt[1], p.plotAt[1]);
  CHECK_EQ((int)b.plotWet, 2);
  CHECK(b.questAway());
  CHECK_EQ((int)b.chessLuck(), (int)LUCK_WON);
  CHECK_EQ(b.bag[ITEM_PEARL], (uint16_t)2);
  b.lastSeenEpoch = p.questEnd;  // already back
  CHECK(!b.questAway());
}

// ---------------------------------------------------------------- points book
TEST(points, el_libro_apunta_de_donde_vienen_y_en_que_se_gastan) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;  // Saturday (5: Monday is 0)
  p.points = 0;
  p.earn(11, PT_CHESS);
  p.earn(5, PT_STEPS);
  p.addPoints(3);              // console, region, farm...: "other"
  CHECK_EQ((int)p.points, 19);
  CHECK(p.buy(ITEM_CANDY));    // 2
  CHECK(p.spend(5));           // leisure
  CHECK_EQ((int)p.ptNow.cat[PT_CHESS], 11);
  CHECK_EQ((int)p.ptNow.cat[PT_STEPS], 5);
  CHECK_EQ((int)p.ptNow.cat[PT_OTHER], 3);
  CHECK_EQ((int)p.ptNow.cat[PT_SHOP], 2);
  CHECK_EQ((int)p.ptNow.cat[PT_FUN], 5);
  CHECK_EQ((int)p.ptNow.dayIn[5], 19);
  CHECK_EQ((int)p.ptNow.dayOut[5], 7);
  CHECK_EQ((int)p.ptNow.dayIn[4], 0);
  p.chessPtsTotal += 11;
  p.chessMedals(2, false);
  CHECK_EQ((int)p.ptNow.wins, 2);
}

TEST(points, hockey_un_punto_cada_5_minutos_y_tope_diario) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.points = 0;
  CHECK_EQ((int)p.hockey(4), 0);    // doesn't reach 5 yet
  CHECK_EQ((int)p.hockey(8), 2);    // 12 minutes: 2
  CHECK_EQ((int)p.hockey(20), 4);   // 32: 6, the cap
  CHECK_EQ((int)p.hockey(30), 0);   // it already has today's 6
  CHECK_EQ((int)p.points, 6);
  CHECK_EQ((int)p.ptNow.cat[PT_HOCKEY], 6);
  CHECK_EQ((int)p.ptNow.cat[PT_OTHER], 0);
  p.lastSeenEpoch += 86400;         // another day: counts again
  CHECK_EQ((int)p.hockey(10), 2);
  p.rename("X");  // saves
  Pet b;
  b.begin();
  b.lastSeenEpoch = p.lastSeenEpoch;
  CHECK_EQ((int)b.hockeyMin, 10);
  CHECK_EQ((int)b.hockey(10), 2);   // keeps adding from the 10 saved
}

// home reward: a parent's phone Shortcut (phonesteps.h) gives points; no daily cap
// (issue #13: before, at most 20)
TEST(points, premio_de_casa_sin_tope_diario) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.points = 0;
  CHECK_EQ((int)p.reward(REWARD_PTS_REQ), REWARD_PTS_REQ);  // once, everything the Shortcut allows (100)
  CHECK_EQ((int)p.reward(0), 0);                            // 0: nothing
  CHECK_EQ((int)p.reward(5), 5);
  CHECK_EQ((int)p.reward(10), 10);
  CHECK_EQ((int)p.reward(10), 10);
  CHECK_EQ((int)p.reward(10), 10);  // past the old 20
  CHECK_EQ((int)p.points, 135);
  CHECK_EQ((int)p.rewardPts, 135);
  CHECK_EQ((int)p.ptNow.cat[PT_REWARD], 135);  // its own line in the book
  CHECK_EQ((int)p.ptNow.cat[PT_OTHER], 0);
  CHECK_EQ((int)p.ptNow.dayIn[5], 135);        // counts as earned
  p.lastSeenEpoch += 86400;  // another day: today's count starts over
  CHECK_EQ((int)p.reward(4), 4);
  CHECK_EQ((int)p.rewardPts, 4);
  p.rename("X");  // saves
  Pet b;
  b.begin();
  b.lastSeenEpoch = p.lastSeenEpoch;
  CHECK_EQ((int)b.rewardPts, 4);
  CHECK_EQ((int)b.reward(10), 10);
  CHECK_EQ((int)b.rewardPts, 14);  // continues from the 4 saved
  for (int i = 0; i < 30; i++) CHECK_EQ((int)b.reward(10), 10);
  CHECK_EQ((int)b.rewardPts, 255);  // today's count (only for the banner) stays at 255
}

// Pokemon GO Plus: every catch and every spin pay, with no daily cap; flees don't
TEST(points, pokemon_go_plus_pays_every_catch_and_spin_with_no_cap) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.points = 0;
  uint8_t item;
  CHECK_EQ((int)p.pgoEvent(PGP_EV_CAUGHT, item), 5);
  CHECK_EQ((int)p.pgoEvent(PGP_EV_SPUN, item), 2);
  CHECK_EQ((int)p.pgoEvent(PGP_EV_FLED, item), 0);  // fleeing doesn't count
  CHECK_EQ((int)p.pgoFled, 1);
  CHECK_EQ((int)p.points, 7);
  for (int i = 0; i < 100; i++) p.pgoEvent(PGP_EV_CAUGHT, item);
  CHECK_EQ((int)p.points, 507);               // no cap
  CHECK_EQ((int)p.pgoPts, 507);               // and today's total goes past a byte
  CHECK_EQ((int)p.ptNow.cat[PT_PGO], 507);    // its place in the book
  CHECK_EQ((int)p.ptNow.cat[PT_OTHER], 0);
  CHECK_EQ((int)p.ptNow.dayIn[5], 507);       // counts as earned
  CHECK_EQ((int)p.pgoCatch, 101);
  // another kind of event (pokemon nearby, bag full...) does nothing
  CHECK_EQ((int)p.pgoEvent(PGP_EV_MON_NEAR, item), 0);
  CHECK_EQ((int)p.pgoEvent(PGP_EV_BAG_FULL, item), 0);
  CHECK_EQ((int)item, 0xFF);
  CHECK_EQ((int)p.points, 507);
  p.rename("X");  // saves
  Pet b;
  b.begin();
  b.lastSeenEpoch = p.lastSeenEpoch;
  CHECK_EQ((int)b.pgoCatch, 101);
  CHECK_EQ((int)b.pgoPts, 507);
  b.pgoEvent(PGP_EV_SPUN, item);
  CHECK_EQ((int)b.pgoPts, 509);  // continues from what was saved
  b.lastSeenEpoch += 86400;      // another day: today's total starts over, the points stay
  b.pgoEvent(PGP_EV_SPUN, item);
  CHECK_EQ((int)b.pgoPts, 2);
  CHECK_EQ((int)b.points, 511);
}

// a save from when the points were capped: today's total was a byte with another name
TEST(points, pokemon_go_plus_reads_the_capped_total) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  uint8_t item;
  p.pgoEvent(PGP_EV_SPUN, item);
  p.rename("X");  // saves
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.remove("pgptd");
  pr.putUChar("pgpts", 6);
  pr.end();
  Pet b;
  b.begin();
  CHECK_EQ((int)b.pgoPts, 6);
}

// turning Go Plus on or off zeroes caught/spun/fled, but not today's points or the items' cap
TEST(points, pokemon_go_plus_toggle_resets_counts_not_the_item_cap) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.points = 0;
  uint8_t item;
  for (int i = 0; i < 2000; i++) p.pgoEvent(PGP_EV_SPUN, item);
  p.pgoEvent(PGP_EV_FLED, item);
  CHECK_EQ((int)p.pgoItems, PGO_ITEMS_MAX);
  p.pgoResetCounts();
  CHECK_EQ((int)p.pgoCatch, 0);
  CHECK_EQ((int)p.pgoSpin, 0);
  CHECK_EQ((int)p.pgoFled, 0);
  CHECK_EQ((int)p.pgoPts, 4000);
  CHECK(p.savePending());
  for (int i = 0; i < 2000; i++) {
    p.pgoEvent(PGP_EV_SPUN, item);
    CHECK_EQ((int)item, 0xFF);  // toggling doesn't reopen today's items
  }
  CHECK_EQ((int)p.pgoSpin, 2000);
}

TEST(points, pokemon_go_plus_alegra_y_trae_objetos_con_tope) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.joy = 50;
  uint8_t item;
  p.pgoEvent(PGP_EV_CAUGHT, item);
  CHECK_EQ((int)p.joy, 52);
  p.pgoEvent(PGP_EV_FLED, item);
  CHECK_EQ((int)p.joy, 51);
  uint16_t bag[ITEM_COUNT];
  memcpy(bag, p.bag, sizeof(bag));
  int traidos = 0;
  for (int i = 0; i < 2000; i++) {
    p.pgoEvent(PGP_EV_SPUN, item);
    if (item != 0xFF) {
      traidos++;
      CHECK(item == ITEM_CANDY || item == ITEM_MEDICINE || item == ITEM_POTION_STR || item == ITEM_POTION_SPD);
    }
  }
  CHECK_EQ(traidos, PGO_ITEMS_MAX);  // 2000 spins: surely reaches the cap, and doesn't go past it
  int mas = 0;
  for (int k = 0; k < ITEM_COUNT; k++) mas += p.bag[k] - bag[k];
  CHECK_EQ(mas, PGO_ITEMS_MAX);
}

// the book saved before Pokemon GO Plus (7 sections) is read with each number in its place
TEST(points, el_libro_de_antes_del_go_plus_se_lee_bien) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.rename("X");
  struct {
    uint16_t week, dayIn[7], dayOut[7], cat[7], wins;
  } viejo = {};
  viejo.week = ptWeekOf(SAB);
  viejo.dayIn[5] = 30;
  const uint16_t cats[7] = { 11, 5, 6, 4, 3, 2, 7 };  // chess, steps, hockey, reward, other, shop, leisure
  memcpy(viejo.cat, cats, sizeof(cats));
  viejo.wins = 1;
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.putBytes("ptwk", &viejo, sizeof(viejo));
  pr.end();
  Pet b;
  b.begin();
  CHECK_EQ((int)b.ptNow.dayIn[5], 30);
  CHECK_EQ((int)b.ptNow.cat[PT_CHESS], 11);
  CHECK_EQ((int)b.ptNow.cat[PT_STEPS], 5);
  CHECK_EQ((int)b.ptNow.cat[PT_HOCKEY], 6);
  CHECK_EQ((int)b.ptNow.cat[PT_REWARD], 4);
  CHECK_EQ((int)b.ptNow.cat[PT_PGO], 0);
  CHECK_EQ((int)b.ptNow.cat[PT_OTHER], 3);
  CHECK_EQ((int)b.ptNow.cat[PT_SHOP], 2);
  CHECK_EQ((int)b.ptNow.cat[PT_FUN], 7);
  CHECK_EQ((int)b.ptNow.wins, 1);
}

// the book saved before the rewards (6 sections) is read with each number in its place
TEST(points, el_libro_de_antes_de_los_premios_se_lee_bien) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.rename("X");
  struct {
    uint16_t week, dayIn[7], dayOut[7], cat[6], wins;
  } viejo = {};
  viejo.week = ptWeekOf(SAB);
  viejo.dayIn[5] = 25;
  viejo.dayOut[5] = 9;
  const uint16_t cats[6] = { 11, 5, 6, 3, 2, 7 };  // chess, steps, hockey, other, shop, leisure
  memcpy(viejo.cat, cats, sizeof(cats));
  viejo.wins = 2;
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.putBytes("ptwk", &viejo, sizeof(viejo));
  pr.end();
  Pet b;
  b.begin();
  CHECK_EQ((int)b.ptNow.week, (int)ptWeekOf(SAB));
  CHECK_EQ((int)b.ptNow.dayIn[5], 25);
  CHECK_EQ((int)b.ptNow.dayOut[5], 9);
  CHECK_EQ((int)b.ptNow.cat[PT_CHESS], 11);
  CHECK_EQ((int)b.ptNow.cat[PT_STEPS], 5);
  CHECK_EQ((int)b.ptNow.cat[PT_HOCKEY], 6);
  CHECK_EQ((int)b.ptNow.cat[PT_REWARD], 0);
  CHECK_EQ((int)b.ptNow.cat[PT_OTHER], 3);
  CHECK_EQ((int)b.ptNow.cat[PT_SHOP], 2);
  CHECK_EQ((int)b.ptNow.cat[PT_FUN], 7);
  CHECK_EQ((int)b.ptNow.wins, 2);
}

TEST(points, la_semana_siguiente_trae_el_resumen) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.earn(20, PT_CHESS);
  CHECK(!p.ptReport);
  p.lastSeenEpoch += 86400;   // Sunday: the same week
  p.earn(5, PT_STEPS);
  CHECK_EQ((int)p.ptNow.cat[PT_CHESS], 20);
  CHECK(!p.ptReport);
  p.lastSeenEpoch += 86400;   // Monday: new week
  p.ptRoll();
  CHECK(p.ptReport);
  CHECK_EQ((int)p.ptLast.cat[PT_CHESS], 20);
  CHECK_EQ((int)p.ptLast.cat[PT_STEPS], 5);
  CHECK_EQ((int)p.ptNow.cat[PT_CHESS], 0);
  p.rename("X");  // saves
  Pet b;
  b.begin();
  b.lastSeenEpoch = p.lastSeenEpoch;
  CHECK(b.ptReport);
  CHECK_EQ((int)b.ptLast.cat[PT_CHESS], 20);
  p.ptReport = false;
  p.lastSeenEpoch += 15 * 86400;  // two weeks with nothing: no summary of an empty week
  p.ptRoll();
  CHECK(!p.ptReport);
  CHECK_EQ((int)p.ptLast.cat[PT_CHESS], 0);
}

TEST(points, la_hora_que_vuelve_a_la_semana_anterior_no_vacia_el_libro) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = (SAB + 2) * 86400 + 60;  // Monday 00:01 (clock fast): new week
  p.ptRoll();
  p.earn(9, PT_CHESS);
  uint16_t semana = p.ptNow.week;
  p.lastSeenEpoch = (SAB + 2) * 86400 - 60;  // NTP: it was still Sunday 23:59
  p.ptRoll();
  CHECK_EQ((int)p.ptNow.week, (int)semana);
  CHECK_MSG(p.ptNow.cat[PT_CHESS] == 9, "a week back doesn't empty this week's");
}

TEST(points, sin_reloj_no_vacia_el_libro) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = SAB * 86400 + 43200;
  p.earn(9, PT_CHESS);
  uint16_t semana = p.ptNow.week;
  p.lastSeenEpoch = 0;  // boot without a valid time (RTC without a battery) until NTP's arrives
  p.earn(2, PT_STEPS);
  CHECK_EQ((int)p.ptNow.week, (int)semana);
  CHECK_MSG(p.ptNow.cat[PT_CHESS] == 9, "without a clock the week's book isn't emptied");
  CHECK_MSG(p.ptLast.week != 65535, "nor is an impossible previous week recorded");
}

TEST(points, sin_reloj_no_hay_suerte_de_ajedrez) {
  Pet p;
  makePet(p, 4);  // never played: chessDay and chessWinDay are 0, like "today" without a clock
  p.lastSeenEpoch = 0;
  CHECK_EQ((int)p.chessLuck(), (int)LUCK_NONE);
  p.lastSeenEpoch = SAB * 86400;
  CHECK_EQ((int)p.chessLuck(), (int)LUCK_NONE);
}

TEST(save, guardar_deja_la_partida_marcada_como_iniciada) {
  // A restore that fails halfway may have erased "init" (nvs_erase_all) before
  // writing it; the game in RAM is saved again, and on boot an egg must not come out
  Pet p;
  makePet(p, 4);
  p.points = 123;
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.remove("init");
  pr.end();
  p.markDirty();
  p.flushSave();
  Pet b;
  b.begin();
  CHECK_EQ((int)b.points, 123);
  CHECK(!b.isEgg());
  CHECK_EQ((int)b.speciesId, (int)p.speciesId);
}

// ---------------------------------------------------------------- album
TEST(memoir, cada_final_deja_una_pagina) {
  Pet p;
  makePet(p, 4);
  MemRec r;
  CHECK(!p.takeMemoir(r));
  p.lastSeenEpoch = 1000u * 86400 + 600;
  p.rename("FIRE");
  p.medals = MED_LV10 | MED_BOND;
  p.release();
  CHECK(p.takeMemoir(r));
  CHECK_EQ(r.endType, (uint8_t)CER_RELEASE);
  CHECK_EQ(r.speciesId, (int16_t)4);
  CHECK_EQ(r.endEpoch, (uint32_t)(1000u * 86400 + 600));
  CHECK_EQ(r.medals, (uint16_t)(MED_LV10 | MED_BOND));
  CHECK_STREQ(r.nick, "FIRE");
  CHECK_MSG(!p.takeMemoir(r), "only once");
}

TEST(memoir, la_fecha_de_nacimiento_viaja_con_la_granja) {
  mockNvsReset();
  mockSetMillis(0);
  Pet p;
  p.begin();
  p.lastSeenEpoch = 1000u * 86400 + 7200;
  p.chooseStarter(4);
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK_EQ(p.bornEpoch, (uint32_t)(1000u * 86400 + 7200));
  PetRec r;
  p.exportRec(r);
  CHECK_EQ(r.ver, (uint8_t)PET_REC_VER);
  Pet q;
  makePet(q, 7);
  q.importRec(r);
  CHECK_EQ(q.bornEpoch, (uint32_t)(1000u * 86400 + 7200));
  r.ver = 1;  // old card: no date
  q.importRec(r);
  CHECK_EQ(q.bornEpoch, (uint32_t)0);
}

// ---------------------------------------------------------------- personality
TEST(nature, cada_caracter_tiene_su_mania) {
  Pet p;
  makePet(p, 4);
  CHECK(p.nature < NAT_COUNT);
  p.nature = NAT_GLUTTON;
  p.fullness = 50;
  p.feed();
  CHECK_EQ(p.fullness, (uint8_t)80);  // +30 instead of +25
  mockAdvanceMillis(EAT_ANIM_MS + 1);
  p.nature = NAT_PLAYFUL;
  p.joy = 50;
  p.play();
  CHECK_EQ(p.joy, (uint8_t)80);
  p.nature = NAT_TIDY;
  p.joy = 50;
  p.clean();
  CHECK_EQ(p.joy, (uint8_t)58);
}

TEST(nature, al_gloton_le_baja_mas_la_comida) {
  auto comida = [](uint8_t nat) {
    Pet p;
    makePet(p, 4);
    p.nature = nat;
    setStats(p, 90, 90, 90, 90);
    p.ageMinutes = 100;
    randomSeed(77);
    advance(p, 8);  // goes through 104 and 108
    return p.fullness;
  };
  CHECK_EQ(comida(NAT_GLUTTON), (uint8_t)(comida(NAT_EASY) - 2));
}

TEST(nature, viaja_con_la_granja_y_se_guarda) {
  Pet a;
  makePet(a, 4);
  a.nature = NAT_LAZY;
  PetRec r;
  a.exportRec(r);
  Pet b;
  makePet(b, 7);
  b.importRec(r);
  CHECK_EQ(b.nature, (uint8_t)NAT_LAZY);
  b.rename("Z");
  Pet c;
  c.begin();
  CHECK_EQ(c.nature, (uint8_t)NAT_LAZY);
}

// ---------------------------------------------------------------- accessories
TEST(accessory, se_compra_una_vez_y_se_pone_y_quita) {
  Pet p;
  makePet(p, 4);
  p.points = 20;
  CHECK(!p.buyAccessory(ACC_CROWN));  // 80: not enough
  CHECK(p.buyAccessory(ACC_BOW));
  CHECK_EQ(p.points, (int32_t)5);
  CHECK_EQ(p.accWorn, (uint8_t)(ACC_BOW + 1));
  CHECK_MSG(!p.buyAccessory(ACC_BOW), "it already has it");
  p.wearAccessory(ACC_BOW);
  CHECK_EQ(p.accWorn, (uint8_t)0);
  p.wearAccessory(ACC_CAP);  // doesn't have it
  CHECK_EQ(p.accWorn, (uint8_t)0);
  p.rename("Q");
  Pet q;
  q.begin();
  CHECK_EQ(q.accOwned, (uint8_t)(1 << ACC_BOW));
}

// ---------------------------------------------------------------- night
TEST(night, se_duerme_solo_tarde_y_se_levanta_por_la_manana) {
  Pet p;
  makePet(p, 4);
  p.nightCheck(22 * 60, true);
  CHECK(!p.sleeping);
  p.nightCheck(23 * 60 + 5, false);  // they're still using it
  CHECK(!p.sleeping);
  p.nightCheck(23 * 60 + 5, true);
  CHECK(p.sleeping);
  CHECK(p.autoSlept);
  p.nightCheck(3 * 60, true);
  CHECK(p.sleeping);
  p.nightCheck(7 * 60, true);
  CHECK(!p.sleeping);
  CHECK(!p.autoSlept);
}

TEST(night, si_lo_duerme_el_jugador_no_lo_despierta) {
  Pet p;
  makePet(p, 4);
  p.toggleLight();
  p.nightCheck(8 * 60, true);
  CHECK_MSG(p.sleeping, "the player put it to sleep: it keeps sleeping");
}

TEST(night, de_noche_encender_la_pantalla_no_lo_despierta) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = 1000u * 86400 + 2 * 3600;  // 2 in the morning
  p.screenNap(true);
  p.screenNap(false);
  CHECK(p.sleeping);
  CHECK(p.autoSlept);
  p.nightCheck(7 * 60 + 1, true);
  CHECK(!p.sleeping);
}

// ---------------------------------------------------------------- growing on the farm
TEST(farm, en_la_granja_crece_a_un_decimo_y_vuelve_sano) {
  Pet a;
  makePet(a, 4);
  a.lastSeenEpoch = 1000u * 86400;
  a.ageMinutes = 7 * 60;
  a.sick = true;
  a.fullness = 5;
  a.poops = 3;
  PetRec r;
  a.exportRec(r);
  CHECK_EQ(r.farmEpoch, (uint32_t)(1000u * 86400));
  CHECK_EQ(r.ver, (uint8_t)PET_REC_VER);
  // 3 days later: 72 h / 10 = 7.2 h more age
  Pet b;
  makePet(b, 7);
  b.lastSeenEpoch = 1000u * 86400 + 3 * 86400;
  b.importRec(r);
  CHECK_EQ(b.ageMinutes, (uint32_t)(7 * 60 + 3 * 24 * 60 / FARM_GROWTH_DIV));
  CHECK_EQ(b.level(), levelOf(4, 0, 7 * 60 + 3 * 24 * 60 / FARM_GROWTH_DIV));  // Charmander: Lv.3
  CHECK(!b.sick);
  CHECK(b.fullness >= 80);
  CHECK_EQ(b.poops, (uint8_t)0);
  CHECK_EQ(b.speciesId, (int16_t)4);  // not evolved (CHARMANDER evolves at 16)
}

TEST(farm, el_nivel_de_la_granja_se_calcula_con_la_hora) {
  CHECK_EQ(farmAge(600, 0, 2000000), (uint32_t)600);  // no entry date: doesn't grow
  CHECK_EQ(farmAge(600, 1000000, 1000000 + 36000), (uint32_t)(600 + 60));  // 10 h -> 1 h
  CHECK_EQ(levelOf(150, 0, farmAge(0, 1000000, 1000000 + 10 * 3600 * 8)), (uint16_t)3);  // 80 h on the farm = 8 h of age
}

TEST(farm, sacarlo_enseguida_no_lo_cambia) {
  Pet a;
  makePet(a, 4);
  a.lastSeenEpoch = 1000u * 86400;
  a.fullness = 30;
  a.sick = true;
  PetRec r;
  a.exportRec(r);
  Pet b;
  makePet(b, 7);
  b.lastSeenEpoch = 1000u * 86400 + 600;  // 10 min: neither grows nor heals
  b.importRec(r);
  CHECK_EQ(b.fullness, (uint8_t)30);
  CHECK(b.sick);
}

// ---------------------------------------------------------------- stroking
TEST(stroke, acariciar_alegra_mas_que_tocar) {
  Pet p;
  makePet(p, 4);
  p.joy = 50;
  p.caress();
  CHECK_EQ(p.joy, (uint8_t)55);
  p.stroke();
  CHECK_EQ(p.joy, (uint8_t)63);
  CHECK(p.showHeart());
  p.toggleLight();
  p.stroke();
  CHECK_EQ(p.joy, (uint8_t)63);  // asleep, no
}

// ---------------------------------------------------------------- harvest
TEST(harvest, una_vez_al_dia_desde_las_7_y_poco) {
  Pet p;
  makePet(p, 4);
  uint8_t pts, item;
  int32_t base = p.points;
  p.lastSeenEpoch = 1000u * 86400 + 6 * 3600;  // 6:00: not yet
  CHECK(!p.farmHarvest(12, pts, item));
  p.lastSeenEpoch = 1000u * 86400 + 7 * 3600;
  mockForceRandom(99);  // no candy or medicine
  CHECK(p.farmHarvest(12, pts, item));
  mockClearForcedRandom();
  CHECK_EQ(pts, (uint8_t)2);  // 12 / 5
  CHECK_EQ(item, (uint8_t)0xFF);
  CHECK_EQ(p.points, base + 2);
  CHECK_MSG(!p.farmHarvest(12, pts, item), "only once a day");
  p.lastSeenEpoch += 86400;
  mockForceRandom(99);
  CHECK(p.farmHarvest(40, pts, item));
  mockClearForcedRandom();
  CHECK_EQ(pts, (uint8_t)HARVEST_MAX);
}

TEST(harvest, con_pocos_no_hay_puntos_pero_a_veces_algo) {
  Pet p;
  makePet(p, 4);
  uint8_t pts, item;
  p.lastSeenEpoch = 1000u * 86400 + 8 * 3600;
  mockForceRandom(3);  // < 15: a candy
  CHECK(p.farmHarvest(4, pts, item));
  mockClearForcedRandom();
  CHECK_EQ(pts, (uint8_t)0);
  CHECK_EQ(item, (uint8_t)ITEM_CANDY);
  CHECK_EQ(p.bag[ITEM_CANDY], (uint16_t)1);
  p.lastSeenEpoch += 86400;
  CHECK(!p.farmHarvest(0, pts, item));  // empty farm: nothing
}

TEST(gestures, demasiadas_cosquillas_agobian) {
  Pet p;
  makePet(p, 4);
  p.joy = 50;
  p.pester();
  CHECK_EQ(p.joy, (uint8_t)44);
  p.toggleLight();
  p.pester();
  CHECK_EQ(p.joy, (uint8_t)44);  // asleep it doesn't notice
}

// ---------------------------------------------------------------- heals by itself
TEST(selfmed, con_medicina_en_la_mochila_se_la_toma_solo) {
  Pet p;
  makePet(p, 4);
  setStats(p, 90, 90, 90, 90);
  p.sick = true;
  p.sickMinutes = 0;
  p.bag[ITEM_MEDICINE] = 1;
  p.points = 50;
  advance(p, SELF_MED_MIN - 1);
  CHECK(p.sick);  // not yet
  advance(p, 2);
  CHECK(!p.sick);
  CHECK_EQ(p.bag[ITEM_MEDICINE], (uint16_t)0);
  CHECK_EQ(p.points, (int32_t)50);  // spent no points
  CHECK(p.hasMedal(MED_CURED));
  CHECK(p.takeSelfMed());
  CHECK(!p.takeSelfMed());
}

TEST(selfmed, sin_medicina_no_la_compra_con_los_puntos) {
  Pet p;
  makePet(p, 4);
  setStats(p, 90, 90, 90, 90);
  p.sick = true;
  p.bag[ITEM_MEDICINE] = 0;
  p.points = 50;
  advance(p, SELF_MED_MIN + 5);
  CHECK(p.sick);
  CHECK_EQ(p.points, (int32_t)50);
  CHECK_EQ(p.bag[ITEM_MEDICINE], (uint16_t)0);
  CHECK(!p.takeSelfMed());
}

TEST(selfmed, dormido_no_se_la_toma) {
  Pet p;
  makePet(p, 4);
  p.sick = true;
  p.bag[ITEM_MEDICINE] = 1;
  p.toggleLight();
  advance(p, SELF_MED_MIN + 5);
  CHECK(p.sick);
}

TEST(selfcare, siesta_y_juego_solo) {
  Pet p;
  makePet(p, 4);
  p.energy = 50;
  p.joy = 50;
  p.selfRest();
  CHECK_EQ(p.energy, (uint8_t)54);
  p.selfPlay();
  CHECK_EQ(p.joy, (uint8_t)54);
  CHECK_EQ(p.energy, (uint8_t)53);
}

// ---------------------------------------------------------------- self-care
TEST(guardian, sin_corriente_o_atendido_no_hace_nada) {
  Pet p;
  makePet(p, 4);
  setStats(p, 30, 30, 30, 30);
  p.poops = 0;
  mockForceRandom(99);
  advance(p, 1);
  mockClearForcedRandom();
  CHECK(p.fullness < AUTO_CARE_FROM);
}

TEST(guardian, se_cuida_hasta_la_mitad_de_una_en_una) {
  Pet p;
  makePet(p, 4);
  p.setGuardian(true);
  setStats(p, 20, 20, 20, 20);
  p.poops = 0;
  uint16_t racha = p.streak;
  mockForceRandom(99);  // no new poops
  advance(p, 1);
  CHECK_EQ(p.fullness, (uint8_t)AUTO_CARE_LEVEL);  // first thing: eating
  CHECK(p.hygiene < AUTO_CARE_LEVEL);              // the rest, in the following minutes
  advance(p, 1);
  CHECK(p.hygiene >= AUTO_CARE_LEVEL - 1);
  advance(p, 2);
  mockClearForcedRandom();
  CHECK(p.energy >= AUTO_CARE_LEVEL - 2);
  CHECK(p.joy >= AUTO_CARE_LEVEL - 2);
  CHECK(p.fullness < 100);  // never fills it completely
  CHECK_EQ(p.streak, racha);  // it isn't the player's care
}

// self-care isn't seen or heard: no eating animation, no hearts, no game (that
// turned on the screen, which with USB is on the standby clock, and the amplifier)
TEST(guardian, se_cuida_en_silencio) {
  Pet p;
  makePet(p, 4);
  p.setGuardian(true);
  setStats(p, 20, 20, 20, 20);
  p.poops = 2;
  uint16_t jugadas = p.playSeq;
  mockForceRandom(99);
  for (int i = 0; i < 4; i++) {  // eating, washing, resting and playing: one per minute
    advance(p, 1);
    CHECK(!p.eating());
    CHECK(!p.showHeart());
    CHECK_EQ(p.playSeq, jugadas);
  }
  mockClearForcedRandom();
  CHECK(p.fullness >= AUTO_CARE_FROM);  // and even so it has cared for itself
  CHECK(p.joy >= AUTO_CARE_FROM);
  CHECK_EQ(p.poops, (uint8_t)0);
}

TEST(guardian, dos_cacas_las_limpia_aunque_este_limpio) {
  Pet p;
  makePet(p, 4);
  p.setGuardian(true);
  setStats(p, 90, 90, 90, 90);
  p.poops = 2;
  mockForceRandom(99);
  advance(p, 1);
  mockClearForcedRandom();
  CHECK_EQ(p.poops, (uint8_t)0);
  CHECK(p.hygiene > AUTO_CARE_LEVEL);  // doesn't lower it to half
}

// the same as in sick.con_cacas_acaba_enfermando, but with self-care: never
TEST(guardian, cuidandose_solo_no_enferma) {
  Pet p;
  makePet(p, 4);
  p.setGuardian(true);
  p.weight = 200;  // overweight: it doesn't fix that by itself
  randomSeed(12);
  for (int i = 0; i < 3000; i++) {
    setStats(p, 15, 15, 15, 15);
    p.poops = 3;
    advance(p, 1);
    CHECK_MSG(!p.sick, "sick while caring for itself");
  }
}

// ---------------------------------------------------------------- regions in order
static void registrarHuevosDe(Pet &p, int r) {
  for (int d = REGIONS[r].first; d <= REGIONS[r].last; d++)
    if (DEX_TBL[d].rarity == R_COMUN || DEX_TBL[d].rarity == R_RARO)
      p.dexReg[(d - 1) >> 3] |= (1 << ((d - 1) & 7));
}

TEST(unlock, al_principio_solo_kanto) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)1);
  for (int i = 0; i < 300; i++) {
    randomSeed(i * 31 + 5);
    int16_t d = p.pickEggSpecies(i % 3 == 0 ? EGG_LEGEND : EGG_RARE);
    CHECK_MSG(d >= 1 && d <= 151, "an egg brought a species from a closed region");
  }
}

TEST(unlock, las_de_huevo_de_kanto_abren_johto) {
  Pet p;
  makePet(p, 4);
  registrarHuevosDe(p, 0);
  CHECK(p.regionHatchDone(0));
  CHECK_EQ(p.unlockedRegions(), (uint8_t)2);
  bool johto = false;
  for (int i = 0; i < 400 && !johto; i++) {
    randomSeed(i * 17 + 1);
    int16_t d = p.pickEggSpecies(EGG_COMMON);
    CHECK(d <= 251);
    johto = d >= 152;
  }
  CHECK_MSG(johto, "with Johto open they come from there now");
  // without the evolution ones and legendaries it isn't complete (no reward)
  CHECK_EQ(p.regionDone, (uint16_t)0);
}

TEST(unlock, en_orden_aunque_se_registre_algo_de_mas_adelante) {
  Pet p;
  makePet(p, 4);
  registrarHuevosDe(p, 2);  // all of Hoenn, without Kanto: stays closed
  CHECK_EQ(p.unlockedRegions(), (uint8_t)1);
  registrarHuevosDe(p, 0);
  registrarHuevosDe(p, 1);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)4);  // Kanto, Johto, Hoenn done: Sinnoh opens
}

// easy regions (issue #13, Wi-Fi portal checkbox): with 10 registered from a region,
// of any rarity, the next one opens; turning it off closes nothing
static void registrarN(Pet &p, int16_t desde, int n) {
  for (int16_t d = desde; d < desde + n; d++) p.dexReg[(d - 1) >> 3] |= (1 << ((d - 1) & 7));
}

TEST(unlock, regiones_faciles_abren_con_diez) {
  Pet p;
  makePet(p, 4);
  registrarN(p, 1, 10);  // 10 from Kanto (with the one from makePet)
  CHECK_EQ(p.unlockedRegions(), (uint8_t)1);  // without the checkbox: common and rare ones missing
  p.setEasyRegions(true);
  CHECK(p.easyRegions);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)2);
  registrarN(p, 152, 9);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)2);  // 9 from Johto: not yet
  registrarN(p, 243, 1);                      // the tenth, a legendary: counts too
  CHECK_EQ(p.unlockedRegions(), (uint8_t)3);
  bool hoenn = false;
  for (int i = 0; i < 400; i++) {
    randomSeed(i * 13 + 7);
    int16_t d = p.pickEggSpecies(EGG_COMMON);
    CHECK(d <= REGIONS[2].last);
    hoenn |= d >= REGIONS[2].first;
  }
  CHECK_MSG(hoenn, "with Hoenn open, no egg brought one from Hoenn");
}

TEST(unlock, al_quitar_las_faciles_lo_abierto_sigue_abierto) {
  Pet p;
  makePet(p, 4);
  registrarN(p, 1, 10);
  registrarN(p, 152, 10);
  p.setEasyRegions(true);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)3);
  Pet b;  // saved when changed
  b.begin();
  CHECK(b.easyRegions);
  CHECK_EQ(b.unlockedRegions(), (uint8_t)3);
  p.setEasyRegions(false);
  CHECK(!p.easyRegions);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)3);  // Johto and Hoenn stay open
  registrarN(p, 252, 10);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)3);  // but the next one now goes by the normal rule
  Pet c;
  c.begin();
  CHECK(!c.easyRegions);
  CHECK_EQ(c.unlockedRegions(), (uint8_t)3);  // and after rebooting
  registrarHuevosDe(c, 2);
  CHECK_EQ(c.unlockedRegions(), (uint8_t)4);  // Hoenn complete (common and rare): Sinnoh opens
}

// ---------------------------------------------------------------- abilities
// the same pet with and without an ability, with the same seed
static uint8_t trasMinutos(uint8_t tra, uint8_t trs, bool energia, int min) {
  Pet p;
  makePet(p, 4);
  p.trAtk = tra;
  p.trSpe = trs;
  setStats(p, 95, 95, 95, 95);
  p.ageMinutes = 0;
  randomSeed(99);
  mockForceRandom(99);  // no poops or illness
  advance(p, min);
  mockClearForcedRandom();
  return energia ? p.energy : p.joy;
}

TEST(ability, el_aguante_frena_la_energia) {
  // 100 minutes: without stamina it drops 100; with 100 stamina (50%) it drops 50
  CHECK_EQ(trasMinutos(0, 0, true, 60), (uint8_t)35);
  // with 100 stamina, in minutes 1..60 it doesn't drop in 1..49: it drops 11
  CHECK_EQ(trasMinutos(100, 0, true, 60), (uint8_t)(95 - 11));
  Pet p;
  makePet(p, 4);
  p.trAtk = 60;
  CHECK_EQ(p.staminaPct(), (uint8_t)30);
}

TEST(ability, la_vitalidad_frena_el_animo) {
  CHECK(trasMinutos(0, 100, false, 60) > trasMinutos(0, 0, false, 60));
  Pet p;
  makePet(p, 4);
  p.trSpe = 40;
  CHECK_EQ(p.vitalityPct(), (uint8_t)20);
}

TEST(ability, la_resistencia_rebaja_enfermar) {
  Pet p;
  makePet(p, 4);
  p.trDef = 100;
  CHECK_EQ(p.resistPct(), (uint8_t)60);
  // with maximum risk (11 per thousand) and the roll right at the lowered limit, it doesn't get sick
  setStats(p, 15, 15, 15, 15);
  p.poops = 2;
  p.weight = 60;
  mockForceRandom(11 * 40 / 10);  // 11*(100-60)/10 = 44: isn't < 44
  advance(p, 1);
  mockClearForcedRandom();
  CHECK(!p.sick);
}

TEST(stats, cuentan_los_nacidos_y_los_pasos_de_siempre) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.raisedCount, (uint16_t)1);
  p.lastSeenEpoch = 1000u * 86400;
  p.addSteps(1200);
  p.lastSeenEpoch += 86400;  // another day: today's start from zero, the all-time ones don't
  p.addSteps(300);
  CHECK_EQ(p.stepsToday, (uint32_t)300);
  CHECK_EQ(p.stepsTotal, (uint32_t)1500);
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  p.bag[ITEM_EGG_COMMON] = 1;
  CHECK(p.hatchEgg(EGG_COMMON));
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK_EQ(p.raisedCount, (uint16_t)2);
  p.rename("S");
  Pet q;
  q.begin();
  CHECK_EQ(q.raisedCount, (uint16_t)2);
  CHECK_EQ(q.stepsTotal, (uint32_t)1500);
}

// ---------- shiny candy: the companion becomes shiny right away ----------

TEST(shinycandy, cuesta_500) {
  Pet p;
  makePet(p, 4);
  p.points = 499;
  CHECK_MSG(!p.buy(ITEM_SHINY_CANDY), "499 isn't enough");
  CHECK_EQ(p.bag[ITEM_SHINY_CANDY], (uint16_t)0);
  p.points = 500;
  CHECK(p.buy(ITEM_SHINY_CANDY));
  CHECK_EQ(p.points, (int32_t)0);
  CHECK_EQ(p.bag[ITEM_SHINY_CANDY], (uint16_t)1);
}

TEST(shinycandy, lo_vuelve_shiny_y_lo_apunta_en_la_pokedex_shiny) {
  Pet p;
  makePet(p, 4);
  p.shiny = false;
  CHECK(!p.isShinyRegistered(4));
  p.bag[ITEM_SHINY_CANDY] = 2;
  CHECK(p.useShinyCandy());
  CHECK(p.shiny);
  CHECK(p.isShinyRegistered(4));
  CHECK_EQ(p.bag[ITEM_SHINY_CANDY], (uint16_t)1);
  CHECK_MSG(!p.useShinyCandy(), "already shiny: another isn't used");
  CHECK_EQ(p.bag[ITEM_SHINY_CANDY], (uint16_t)1);
  Pet q;  // saved
  q.begin();
  CHECK(q.shiny);
  CHECK_EQ(q.bag[ITEM_SHINY_CANDY], (uint16_t)1);
}

TEST(shinycandy, sin_caramelo_con_huevo_sin_compañero_o_en_la_despedida_no_se_gasta) {
  Pet p;
  makePet(p, 4);
  p.shiny = false;
  CHECK(!p.useShinyCandy());  // no candy
  CHECK(!p.shiny);
  mockNvsReset();
  Pet e;
  e.begin();  // the egg from the start
  CHECK(e.isEgg());
  e.bag[ITEM_SHINY_CANDY] = 1;
  CHECK(!e.useShinyCandy());
  CHECK_EQ(e.bag[ITEM_SHINY_CANDY], (uint16_t)1);
  Pet h;
  dejarHueco(h);
  h.bag[ITEM_SHINY_CANDY] = 1;
  CHECK(!h.useShinyCandy());
  CHECK_EQ(h.bag[ITEM_SHINY_CANDY], (uint16_t)1);
  Pet c;
  makePet(c, 4);
  c.shiny = false;
  c.startCollect();
  c.bag[ITEM_SHINY_CANDY] = 1;
  CHECK(!c.useShinyCandy());
  CHECK_EQ(c.bag[ITEM_SHINY_CANDY], (uint16_t)1);
  CHECK(!c.shiny);
}
