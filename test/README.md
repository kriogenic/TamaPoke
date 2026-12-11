# Tests

A test suite that runs **on the PC, without a board**: it compiles the pure logic of the
firmware (`pet.cpp`, `i18n.cpp`, `dex.h`) against some Arduino shims and
runs it with a fake clock and `random()`, so the results are
deterministic and take less than a second.

```bash
./test/run_tests.sh           # everything
./test/run_tests.sh --asan    # also with AddressSanitizer + UBSan
```

Or in parts:

```bash
cd test && make               # only the firmware logic
cd test && make FILTER=evolve # only the tests with "evolve" in the name
cd test && make asan          # with sanitizers
python3 test/test_tools.py    # only the tools/ scripts
```

## What's covered

| File | What it checks |
|---|---|
| `test_pet.cpp` | egg and starter choice, food, stats tick, sleep, care mistakes, levels, evolution (including Eevee's branch), battle stats, training and minigame, streak and bond, medals, ceremonies, offline progress and saving to NVS |
| `test_dex.cpp` | Pokedex integrity: ASCII names, evolution chains without loops, every species reachable, no line impossible to complete, UI buffer limits |
| `test_i18n.cpp` | all 6 languages complete, without accents (the GFX font is ASCII), and with the same `%u`/`%s` the sketch passes in each call |
| `test_tools.py` | the `tools/` scripts compile, the Pokedex data is consistent and `dex.h` still matches what `tools/gen_dex.py` generates |

## How it's set up

- `shim/Arduino.h` + `shim/Preferences.h` + `shim/shim.cpp`: the minimum of Arduino
  that `pet.cpp` and `i18n.cpp` use. The clock (`millis()`) and `random()` are fake
  and controllable; `Preferences` is an in-memory map that imitates NVS, so
  a reboot can be simulated by creating another `Pet` and calling `begin()`.
- `framework.h` + `main.cpp`: our own micro framework, with no dependencies.
- Tests marked with `TEST_KNOWN_ISSUE` describe the **correct**
  behaviour of something that fails today: they don't break the suite, they're listed
  separately, and they warn if one day they start passing (so the mark can be removed).

## What's NOT covered

Everything that needs the board: screen and touch (`TamaPoke.ino` and its `.ino` tabs), audio
(`audio.cpp`), SD card (`sdmon.cpp`) and RTC/battery (`rtcbat.cpp`). The
sketch (`.ino`) isn't compiled here either: that needs `arduino-cli` with the ESP32 core.
