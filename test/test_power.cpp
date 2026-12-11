// Power consumption policy (power.h).
#include "framework.h"
#include "../power.h"
#include "../audio.h"

static PowerCtx ctx(uint32_t idle) {
  PowerCtx c = {};
  c.idleMs = idle;
  c.usb = false;
  c.batPct = 80;
  return c;
}

TEST(power, idleSince_no_desborda_si_el_toque_es_posterior_al_reloj_leido) {
  CHECK_EQ((int)idleSince(1000, 400), 600);
  CHECK_EQ((int)idleSince(1000, 1000), 0);
  CHECK_EQ((int)idleSince(1000, 1002), 0);               // the tap was handled 2 ms after reading the clock
  CHECK_EQ((int)dimStageFor(idleSince(1000, 1002)), (int)DIM_AWAKE);
  CHECK_EQ((int)idleSince(1000, 2500), 0);               // la vuelta se paro 1,5 s (NVS) y luego llego el toque
  CHECK_EQ((int)dimStageFor(idleSince(1000, 2500)), (int)DIM_AWAKE);
  CHECK_EQ((int)idleSince(5, 0xFFFFFFF0u), 21);
  CHECK(idleSince(0x90000000u, 0) == 0x90000000u);       // 28 days untouched: not mistaken for a future tap          // 49-day clock wrap
}

TEST(power, los_escalones_de_atenuacion_son_los_de_siempre) {
  CHECK_EQ((int)dimStageFor(0), (int)DIM_AWAKE);
  CHECK_EQ((int)dimStageFor(90000), (int)DIM_AWAKE);
  CHECK_EQ((int)dimStageFor(90001), (int)DIM_LOW);
  CHECK_EQ((int)dimStageFor(300000), (int)DIM_LOW);
  CHECK_EQ((int)dimStageFor(300001), (int)DIM_OFF);
}

TEST(power, el_brillo_no_cambia_con_bateria_normal) {
  PowerCtx c = ctx(0);
  CHECK_EQ((int)brightnessFor(c), 145);       // battery
  c.usb = true;
  CHECK_EQ((int)brightnessFor(c), 180);       // USB
  c = ctx(100000);
  CHECK_EQ((int)brightnessFor(c), 60);        // dimmed
  c.sleeping = true;
  CHECK_EQ((int)brightnessFor(c), 10);
  c = ctx(400000);
  CHECK_EQ((int)brightnessFor(c), 8);
  c = ctx(0);
  c.screenOff = true;
  CHECK_EQ((int)brightnessFor(c), 0);
}

TEST(power, con_poca_bateria_el_brillo_tiene_tope_y_no_sube_nunca) {
  PowerCtx c = ctx(0);
  c.batPct = 15;
  CHECK_EQ((int)brightnessFor(c), 100);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 60);
  c.charging = true;                           // charging: no restrictions
  CHECK_EQ((int)brightnessFor(c), 145);
  c = ctx(100000);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 60);         // the cap doesn't raise an already lower brightness
  c = ctx(400000);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 8);
}

TEST(power, el_periodo_de_frame_crece_con_la_inactividad_y_nunca_es_cero_con_pantalla_encendida) {
  uint32_t prev = 0;
  for (uint32_t idle = 0; idle <= 600000; idle += 1000) {
    PowerCtx c = ctx(idle);
    uint32_t ms = frameIntervalMs(c);
    CHECK(ms >= 100);
    CHECK(ms >= prev);
    prev = ms;
  }
  CHECK_EQ((int)frameIntervalMs(ctx(0)), 100);        // active: 10 fps as always
  CHECK_EQ((int)frameIntervalMs(ctx(70000)), 150);
  CHECK_EQ((int)frameIntervalMs(ctx(100000)), 250);
  CHECK_EQ((int)frameIntervalMs(ctx(400000)), 1000);
}

TEST(power, la_pantalla_apagada_manda_sobre_el_resto) {
  PowerCtx off = ctx(0);
  off.screenOff = true;
  CHECK_EQ((int)frameIntervalMs(off), 0);
}

TEST(power, dormido_y_con_poca_bateria_se_dibuja_menos) {
  PowerCtx c = ctx(0);
  c.sleeping = true;
  CHECK_EQ((int)frameIntervalMs(c), 100);              // asleep but in use: smooth
  c.idleMs = 70000;
  CHECK_EQ((int)frameIntervalMs(c), 500);              // asleep and untouched: almost nothing moves
  c = ctx(0);
  c.batPct = 15;
  CHECK_EQ((int)frameIntervalMs(c), 200);
  c.usb = true;                                        // with USB there's no battery saving
  CHECK_EQ((int)frameIntervalMs(c), 100);
}

TEST(power, el_amplificador_solo_esta_encendido_con_el_bicho_despierto_y_activo) {
  PowerCtx c = ctx(1000);
  CHECK(amplifierWanted(c));
  c.sleeping = true;
  CHECK(!amplifierWanted(c));
  c = ctx(100000);
  CHECK(!amplifierWanted(c));
  c = ctx(0);
  c.screenOff = true;
  CHECK(!amplifierWanted(c));
}

TEST(power, light_sleep_con_la_pantalla_apagada_o_casi_apagada_y_sin_usb) {
  PowerCtx c = ctx(0);
  CHECK(!lightSleepAllowed(c));                        // in use: no
  c.idleMs = 100000;
  CHECK(!lightSleepAllowed(c));                        // dimmed: not yet
  c.idleMs = 400000;
  CHECK(lightSleepAllowed(c));                         // nearly off: yes
  c.usb = true;
  CHECK(!lightSleepAllowed(c));                        // with USB never
  c = ctx(0);
  c.screenOff = true;
  CHECK(lightSleepAllowed(c));
  c.usb = true;
  CHECK(!lightSleepAllowed(c));
  CHECK_EQ((int)idleDelayMs(c), 20);
  c.screenOff = false;
  CHECK_EQ((int)idleDelayMs(c), 1);
}

TEST(power, apagada_con_pwr_el_toque_no_la_enciende) {
  PowerCtx c = ctx(0);
  CHECK(touchWakes(c));      // on: the tap counts
  c.idleMs = 400000;
  CHECK(touchWakes(c));      // nearly off from inactivity: a tap wakes it
  c.usb = true;
  CHECK(touchWakes(c));      // standby clock: also
  c = ctx(0);
  c.screenOff = true;
  CHECK(!touchWakes(c));     // turned off with PWR: only the button
  c.usb = true;
  CHECK(!touchWakes(c));
}

TEST(power, la_bateria_se_lee_menos_veces_con_la_pantalla_apagada) {
  CHECK_EQ((int)powerCacheMs(ctx(0)), 2000);
  CHECK_EQ((int)powerCacheMs(ctx(400000)), 10000);
  PowerCtx off = ctx(0);
  off.screenOff = true;
  CHECK_EQ((int)powerCacheMs(off), 10000);
}

// Scenario: the creature is touched and left for 10 minutes. The flushed frames are counted (each one
// is 466*466*2 bytes over QSPI) and the loop wake-ups with the old policy
// (10 fps always, 1 ms pause) and with the new one.
TEST(power, diez_minutos_sin_tocar_vuelcan_mucho_menos_que_antes) {
  const uint32_t frameBytes = 466u * 466u * 2u;
  uint64_t before = 0, after = 0;
  uint32_t lastAfter = 0;
  for (uint32_t t = 0; t < 600000; t += 10) {
    if (t % 100 == 0) before += frameBytes;           // before: a frame every 100 ms
    uint32_t iv = frameIntervalMs(ctx(t));
    if (iv && t - lastAfter >= iv) { after += frameBytes; lastAfter = t; }
  }
  double ratio = (double)after / (double)before;
  CHECK(ratio < 0.35);                                 // at least 65 % less data over QSPI (comes out ~0.32)
}

TEST(power, con_la_pantalla_apagada_y_sin_usb_el_bucle_despierta_cinco_veces_por_segundo) {
  PowerCtx c = ctx(0);
  c.screenOff = true;
  CHECK(lightSleepAllowed(c));
  CHECK_EQ(1000 / POWER_SLEEP_MS, 5);                  // before: 1000 wake-ups per second
}

TEST(power, enchufado_y_sin_tocar_es_reloj_de_espera) {
  PowerCtx c = ctx(100000);  // 100 s untouched
  CHECK(!standbyClock(c));    // on battery: it dims as always
  c.usb = true;
  CHECK(standbyClock(c));
  CHECK_EQ((int)brightnessFor(c), 45);
  c.sleeping = true;
  CHECK_EQ((int)brightnessFor(c), 12);
  c.idleMs = 400000;  // it doesn't turn off completely either
  CHECK_EQ((int)brightnessFor(c), 12);
  c.screenOff = true;
  CHECK(!standbyClock(c));
  CHECK_EQ((int)brightnessFor(c), 0);
  PowerCtx a = ctx(10000);
  a.usb = true;
  CHECK(!standbyClock(a));  // just touched: the normal screen
}

// ---- settings brightness level (ported from socquique#34) ----

TEST(power, el_nivel_alto_deja_los_brillos_de_siempre) {
  PowerCtx c = ctx(0);
  CHECK_EQ((int)c.userDim, 0);
  CHECK_EQ((int)brightnessFor(c), 145);
  c.usb = true;
  CHECK_EQ((int)brightnessFor(c), 180);
  c.idleMs = 100000;  // standby clock (plugged in and still)
  CHECK(standbyClock(c));
  CHECK_EQ((int)brightnessFor(c), 45);
  CHECK_EQ((int)userBrightPct(0), 100);
}

TEST(power, el_nivel_de_ajustes_escala_todos_los_brillos) {
  PowerCtx c = ctx(0);
  c.userDim = 1;
  CHECK_EQ((int)brightnessFor(c), 87);  // 145 at 60 %
  c.userDim = 2;
  CHECK_EQ((int)brightnessFor(c), 43);  // 145 at 30 %
  c.usb = true;
  CHECK_EQ((int)brightnessFor(c), 54);  // 180 at 30 %
  c.idleMs = 100000;                    // the standby clock goes down too
  CHECK_EQ((int)brightnessFor(c), 13);
  c.sleeping = true;
  CHECK_EQ((int)brightnessFor(c), 3);
}

TEST(power, en_bajo_cada_escalon_sigue_por_debajo_del_anterior_y_nunca_se_apaga) {
  PowerCtx c = ctx(0);
  c.userDim = 2;
  uint8_t awake = brightnessFor(c);
  c.idleMs = 100000;
  uint8_t low = brightnessFor(c);
  c.sleeping = true;
  uint8_t lowSleep = brightnessFor(c);
  c.idleMs = 400000;
  uint8_t off = brightnessFor(c);
  CHECK(awake > low);
  CHECK(low > lowSleep);
  CHECK(lowSleep >= 2);
  CHECK(off >= 2);  // never 0: that would be the screen off
  c.screenOff = true;
  CHECK_EQ((int)brightnessFor(c), 0);  // turned off with PWR stays 0
}

TEST(power, el_tope_de_bateria_manda_y_luego_se_aplica_el_nivel) {
  PowerCtx c = ctx(0);
  c.batPct = 5;  // critical: cap 60
  c.userDim = 2;
  CHECK_EQ((int)brightnessFor(c), 18);
  c.batPct = 15;  // low: cap 100
  CHECK_EQ((int)brightnessFor(c), 30);
}

TEST(power, una_lectura_fallida_del_pmu_no_es_una_pulsacion_del_boton) {
  CHECK(pwrShortFromIrq(0x08, 0x08));    // the short press notice
  CHECK(!pwrShortFromIrq(0x00, 0x08));   // nothing
  CHECK(!pwrShortFromIrq(0xF7, 0x08));   // other notices, not that one
  CHECK(!pwrShortFromIrq(-1, 0x08));     // I2C failure: the library stored it as 0xFF (all notices)
}

TEST(power, con_bateria_y_5_min_sin_tocarla_se_apaga_sola_como_con_pwr) {
  PowerCtx c = ctx(400000);                    // battery, a good 5 min untouched
  CHECK(autoScreenOff(c, 60000));
  CHECK(!autoScreenOff(c, 10000));             // "no USB" only just now: it may be a failed PMU read
  c.usb = true;
  CHECK(!autoScreenOff(c, 0));                 // plugged in: the standby clock stays
  c = ctx(200000);
  CHECK(!autoScreenOff(c, 60000));             // only dimmed: not yet
  c = ctx(400000);
  c.screenOff = true;
  CHECK(!autoScreenOff(c, 60000));             // already off
  CHECK(!touchWakes(c));                       // and turned off like this a tap doesn't turn it on either: only the button
}

// issue #9: volume in three levels. High is the usual one; the others lower
TEST(power, los_niveles_de_volumen_bajan_y_el_alto_es_el_de_siempre) {
  CHECK_EQ((int)sfxAmp(0), 5000);
  CHECK(sfxAmp(1) < sfxAmp(0));
  CHECK(sfxAmp(2) < sfxAmp(1));
  CHECK(sfxAmp(2) > 0);
  CHECK_EQ((int)sfxAmp(7), (int)sfxAmp(2));  // an odd saved value doesn't raise the volume
}

// the sound button cycles high, medium, low and off (VOL_LEVELS = off)
TEST(power, el_boton_de_sonido_cicla_alto_medio_bajo_apagado) {
  CHECK_EQ((int)volCycle(0), 1);
  CHECK_EQ((int)volCycle(1), 2);
  CHECK_EQ((int)volCycle(2), VOL_LEVELS);
  CHECK_EQ((int)volCycle(VOL_LEVELS), 0);  // from off, to high
}

TEST(power, con_bateria_la_red_sigue_mientras_la_placa_esta_despierta) {
  PowerCtx c = ctx(0);
  CHECK(netStayOnline(c));   // in use: the phone (points, steps) and Stack-chan get through
  c.idleMs = 100000;
  CHECK(netStayOnline(c));   // dimmed: still awake
  c.idleMs = 400000;
  CHECK(!netStayOnline(c));  // nearly off: goes to sleep, the radio turns off
  c = ctx(0);
  c.screenOff = true;
  CHECK(!netStayOnline(c));  // turned off with PWR
  c.usb = true;
  CHECK(netStayOnline(c));   // with USB, always
  // never at the same time: with the radio on the CPU doesn't sleep (and vice versa)
  for (uint32_t idle : { 0u, 100000u, 400000u })
    for (int off = 0; off < 2; off++)
      for (int usb = 0; usb < 2; usb++) {
        PowerCtx k = ctx(idle);
        k.screenOff = off;
        k.usb = usb;
        CHECK(netStayOnline(k) != lightSleepAllowed(k));
      }
}

// Pokemon GO Plus on: the CPU doesn't sleep (it would cut Bluetooth), but the screen
// turns off anyway and wifi follows its rule: on battery and off, out (it uses much more)
TEST(power, go_plus_no_deja_dormir_la_cpu_pero_si_apagar_la_wifi) {
  PowerCtx c = ctx(0);
  c.screenOff = true;
  CHECK(cpuSleepAllowed(c));
  c.radioHold = true;
  CHECK(!cpuSleepAllowed(c));
  CHECK(lightSleepAllowed(c));    // otherwise it could
  CHECK(!netStayOnline(c));       // wifi turns off anyway
  CHECK_EQ((int)brightnessFor(c), 0);
  CHECK_EQ((int)frameIntervalMs(c), 0);
  c.radioHold = false;
  c.usb = true;
  CHECK(!cpuSleepAllowed(c));     // with USB never, as before
}
// Pokemon GO Plus on: the CPU doesn't sleep (it would cut Bluetooth), but the screen