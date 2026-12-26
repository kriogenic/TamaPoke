# Pokémon GO Plus

The board can act as a **Pokémon GO Plus**. With the Pokémon GO app connected, it
catches Pokémon and spins PokéStops on its own while you walk, and the pet
cheers along. It is a port of [pgpemu](https://github.com/spezifisch/pgpemu)
(Yohanes Nugroho and spezifisch) to NimBLE, running inside the pet firmware:
one board, no second device.

It is **off by default** and only uses Bluetooth while you have it switched on.

## What you need

- The **keys of a real Pokémon GO Plus that you own**. The app only talks to a
  device that passes its certificate handshake, and that needs the device's
  MAC address, device key and blob, dumped from the real accessory. This
  project doesn't include them and can't make them.
- A microSD card in the board (the same one with the sprites).

## Setup

1. Put a file called **`secrets.csv`** in the root of the SD card, one device per
   line:

   ```
   name,icon,mac,key,blob
   ```

   - **name** is your own label for the device (up to 15 characters). It only
     shows on the board.
   - **icon** picks the name the board broadcasts, which decides the icon the
     Pokémon GO app shows for it:

     | icon | Broadcast as |
     |---|---|
     | `0` | Pokemon GO Plus |
     | `1` | EbisuEbisu test |
     | `2` | Pokemon PBP (GO Plus +) |

   - **mac**, **key** and **blob** are hex: 6, 16 and 256 bytes.

   Lines starting with `#` and a header line are skipped. pgpemu's
   [`secrets_to_csv.py`](https://github.com/spezifisch/pgpemu) converts a
   `secrets.yaml` dump into the older `name,mac,key,blob` layout. That still
   works and broadcasts as icon `0`.
2. With several devices in `secrets.csv`, pick one on the
   [Wi-Fi setup page](#settings-on-the-wi-fi-setup-page). Otherwise the first is
   used.
3. On the main screen, swipe **left** to the activities and tap **GO PLUS**.
4. Tap the big **ON / OFF** toggle. The status line shows what it is doing:
   *Waiting for phone*, *Pairing...*, *Connected*.
5. In the Pokémon GO app, open the connected devices settings and connect it
   as a Pokémon GO Plus. The first time, the phone pairs and remembers the
   board.

## The GO PLUS page

| | |
|---|---|
| **ON / OFF** | turns the Go Plus on or off. The setting is remembered across reboots |
| Counts | caught, spun and fled since you last turned it on or off |
| Points / items | today's Go Plus points and items against their daily caps |
| LED slider | the brightness of the [optional LED](#optional-led); only there if the LED is switched on |

### Status messages

| Message | Meaning |
|---|---|
| No SD card | the board has no readable SD card |
| No secrets.csv on SD | the file is missing or has no valid line |
| Waiting for phone | advertising; open the app and connect |
| Pairing... | the app is doing the certificate handshake |
| Connected | ready: it will catch and spin |
| Paused for friends | **MEET** is open (see below) |
| Bluetooth failed | the Bluetooth stack didn't start; turn it off and on, or restart |

## Settings on the Wi-Fi setup page

Open the setup page as usual (swipe down to settings, tap **Wi-Fi**, and join
the board's hotspot). Its **Pokémon GO Plus** section has:

| | |
|---|---|
| **Device** | which line of `secrets.csv` it uses, with the name it broadcasts |
| **Catch Pokémon** | throw Poké Balls at Pokémon on its own (on by default) |
| **Spin PokéStops** | spin PokéStops on its own (on by default) |
| **LED on IO18** | use an [LED on the rear header](#optional-led) (off by default) |

Changing the device while the Go Plus is on restarts its Bluetooth as the new
one. The Wi-Fi fields can stay empty: saving keeps the networks already there.

## Optional LED

An LED on the rear 8-pin header can show that the Go Plus is running. Connect
**IO18** (pin 7) → resistor (330 Ω is fine) → LED → **GND** (pin 2), and tick
**LED on IO18** on the Wi-Fi setup page.

- It is lit while the Go Plus is on, also with the screen off, and goes dark when
  you turn it off, when it switches itself off, or if it couldn't start (no SD
  card, no `secrets.csv`...).
- The slider on the GO PLUS page sets its brightness as you drag it, from 5% to
  100%. It is remembered.
- While the setting is off, the firmware doesn't touch the pin. On the **-G**
  board (with GPS), IO18 may be wired to the GPS module: check yours before
  connecting anything there.

## For the pet

- A **catch** makes the pet happier (+2 joy) and adds 1 bond, within the usual
  daily bond cap. A Pokémon that **flees** makes it a little sad (−1 joy).
- Every **5 catches or spins** earn **1 point**, up to **6 points a day**, so
  chess stays the main way to earn. They show as **GO+** in the points book.
- A **spin** sometimes brings an item (candy, medicine or, rarely, a potion), at
  most **3 a day**.
- Turning it off and on resets the counts on the page, but not the progress
  toward the next point or the daily caps.
- With the screen off it keeps counting, and the pet tells you what it caught
  in a speech bubble when you look again. A full bag or Pokémon box gets a hint
  too.

## Battery

- While it's on, the board **doesn't go into light sleep** on battery, because
  that would drop the Bluetooth link. The screen still turns off as usual, but
  the battery lasts noticeably less.
- If **no phone has been connected for 5 minutes**, it switches itself off and
  tells you ("GO Plus off: no phone"). It stays off until you turn it on again.
  The page shows the countdown.

## Friends

**MEET** (putting two boards side by side) needs Wi-Fi without power saving,
which Bluetooth can't share. While MEET is open, the Go Plus pauses and the
page says *Paused for friends*. It picks up again when you leave MEET. Wi-Fi
sync, weather and mail work alongside it as usual.

## Privacy

- The keys are read from the SD card each time it switches on, kept only in
  memory, and wiped when it switches off. They are **never** saved to the
  board's flash or to `backup.bin`.
- Never commit `secrets.csv`: `.gitignore` and `tools/privacy_check.py` refuse
  it.

## Serial console

At 115200 baud:

| Command | |
|---|---|
| `PGO STATUS` | state, device and today's counts |
| `PGO ON` / `PGO OFF` | switch it on or off |
| `PGO DEV [n]` | list devices in `secrets.csv` with the name each broadcasts, or pick device `n` |
| `PGO IDLE s` | set the no-phone timeout in seconds, for testing (`0` = back to 5 min) |
| `PGO CATCH 0\|1`, `PGO SPIN 0\|1` | the Catch and Spin switches |
| `PGO LED 0\|1` | the LED setting |
| `PGO PAGE` | open the GO PLUS page |
| `PGO EV caught\|spun\|fled\|bag\|box\|balls\|off [n]` | inject events without a phone; they **count for real** (points, items) |

## How it works

| Part | File |
|---|---|
| Handshake state machine, LED-pattern decoder, `secrets.csv` parser, idle timer (pure logic, host-tested) | `pgp_proto.cpp` |
| Certificate crypto | `pgp_cert.cpp` |
| NimBLE GATT server, advertising, button presses | `pgp_ble.cpp` |
| On/off, settings, SD secrets, events for the sketch | `pgp.cpp` |
| The page and the pet's reactions | `pgo_ui.ino` |

The Bluetooth MAC is set to the device's own address only for Bluetooth, so
Wi-Fi and friend pairing keep the board's real MAC.
