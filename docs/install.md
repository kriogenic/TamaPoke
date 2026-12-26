# Build and flash

The easiest way is the [web installer](#web-installer): a browser is all you
need. To build the firmware yourself, see [Build with Arduino](#build-with-arduino).

## Web installer

1. On a computer, open the [web installer](https://kriogenic.github.io/TamaPoke/web/)
   in **Chrome** or **Edge** (other browsers can't talk to USB devices).
2. Plug the board in with a USB-C cable, press **Install TamaPoke** and pick the
   board's port. It takes about a minute.
3. **Erase device:** tick it only on a new board or one that ran other
   firmware. **When updating, leave it unticked:** the installer then only
   writes the program, so your pet, points, friends and Wi-Fi stay. Ticking it
   wipes the board, pet included.
4. No port shows up? Try another cable (some only charge), or hold **BOOT**
   while plugging it in.
5. **SD card:** press **Download the SD files** on the same page (or get
   `tamapoke-sd.zip` from the
   [latest release](https://github.com/kriogenic/TamaPoke/releases/latest)),
   unzip it, copy the `mons` folder to the root of a FAT32 microSD card, put
   the card in the board and restart it. See [SD card](#sd-card).
6. **Wi-Fi:** swipe down to settings and tap **Wi-Fi** (see [Wi-Fi](#wi-fi)).

The installer build has neutral settings: an English UI (change the language in
settings), time and weather for wherever your internet connection is (found
once the board is online) or for a city you enter on the Wi-Fi page, and
chess.com points once you enter a username on that same page.

The installer flashes this fork, Pokémon GO Plus included. The Go Plus stays
off until you add your own `secrets.csv` and switch it on (see
[Pokémon GO Plus](pokemon-go-plus.md)).

## Build with Arduino

Arduino core **esp32 4.0.0** and these libraries
(tested versions):

| Library | Version | Used for |
|---|---|---|
| GFX Library for Arduino | 1.7.0 | CO5300 display over QSPI, framebuffer in PSRAM |
| SensorLib | 0.5.2 | CST9217 touch, PCF85063 RTC, QMI8658 IMU |
| XPowersLib | 0.3.3 | AXP2101 power management and PWR button |
| U8g2 | 2.36.19 | font support |
| ArduinoJson | 7.4.3 | chess.com, Open-Meteo, MCP |
| WebSockets (Markus Sattler) | 2.7.2 | Stack-chan / xiaozhi MCP |

Board settings: **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI**,
partition **16M Flash (3MB APP/9.9MB FATFS)**, USB CDC On Boot **Enabled**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

## Personal settings

Owner name, chess.com username, weather coordinates and time zone go in
`config_private.h`, which is git-ignored (a city or username entered on the
Wi-Fi page takes priority). Copy
[`config_private.example.h`](../config_private.example.h) to `config_private.h`
and fill it in. Without it the firmware builds with neutral example values from
[`config.h`](../config.h) (location found from the connection, chess.com username
only from the Wi-Fi page).

| Setting | What it does |
|---|---|
| `OWNER_NAME` | name used in a few lines ("I love you, …!", birthday); 16 bytes max |
| `CHESS_USER` | default chess.com username; one entered on the Wi-Fi page takes priority; empty = only from the Wi-Fi page |
| `WX_LAT`, `WX_LON`, `WX_TZ` | weather location and IANA time zone (`/` written as `%2F`); without them (and without a city on the Wi-Fi page) the board finds its location from the internet connection |
| `LOCAL_TZ` | POSIX time zone string for NTP |
| `TZ_STD_OFFSET_H`, `TZ_DST_NA` | standard UTC offset in hours, and whether the US/Canada DST rule applies (not used when the place comes from the Wi-Fi page or the connection: then the clock takes that place's current offset from Open-Meteo, daylight saving included) |
| `MAILBOX_URL`, `MAILBOX_KEY` | mailbox for mail with friends; ntfy.sh by default, nothing to set. For your own Cloudflare Worker, its address and key (see "Friends" below) |

## SD card

Copy the folder [`tools/sdcard/mons`](../tools/sdcard/mons) (also in
`tamapoke-sd.zip` on the
[latest release](https://github.com/kriogenic/TamaPoke/releases/latest)) to the
root of the card, so the files end up in `/mons/` (about 290 MB: sprites, shiny sprites,
Pokédex thumbnails and the 9 region landscapes). `python3 tools/send_sd.py`
can also send them over USB, but that is slow for the full set.

**The card must be FAT32.** If the board can't read it, it carries on without the
card and leaves it untouched: format it as FAT32 on a computer, copy the files
again and restart.

For the [Pokémon GO Plus](pokemon-go-plus.md), `secrets.csv` also goes in the
root of the card, next to `mons/`.

## Wi-Fi

On the settings page tap **Wi-Fi**. The board opens an access point called
`TamaPoke`; join it with a phone and open `192.168.4.1` (the page is in the
board's language). Enter up to three networks (for example home, school and a
phone hotspot: the board joins the strongest one it can see; 2.4 GHz only, so
on an iPhone hotspot turn on Maximize Compatibility; public Wi-Fi with a sign-in page,
as in airports and hotels, won't work because the board can't accept it, so use a phone
hotspot there), and optionally
your city and your chess.com username. The city sets the clock's time zone
(with daylight saving) and the weather; if several places share the name, add
the state or country after a comma (`Springfield, IL`, `Lyon, France`). The
board looks it up on [Open-Meteo](https://open-meteo.com/en/docs/geocoding-api)
the next time it is online, shows "City updated" (or "City not found"), and the
page then shows which place it found. Without a city, a board with no location
of its own in `config_private.h` (like the web installer build) finds it from
its internet connection with [ipapi.co](https://ipapi.co/) once it is online
(that service sees the board's public IP address, as every site it talks to
does). The clock follows the time zone of the phone that saved this page (the
page reads it from the phone's settings), because the internet provider's exit
can be far away, even in another time zone; in that case the weather comes from
the city the phone's time zone is named after (`America/Chicago` → Chicago). On
a VPN or some phone hotspots the place can be wrong, and then a city entered
here takes priority. The **Easy regions** box is for a faster game: a region
opens the next one once any 10 of its Pokémon are registered, instead of every
common and rare one (regions already open stay open if it's turned off). The
**Pokémon GO Plus** section picks which `secrets.csv` device it uses and
whether it catches and spins on its own (see [Pokémon GO Plus](pokemon-go-plus.md)). The last field, **Stack-chan voice control**, is only
for a Stack-chan or another xiaozhi voice assistant (see
[Stack-chan / xiaozhi](stack-chan.md)); otherwise leave it
empty. Everything is stored on the board only and never shown again (the page
only marks which networks are saved, and shows the city it found). Leave a field empty to keep what was
saved before, or enter `-` to remove a network (in its name), the city (back to
the default, or to the place found from the connection), the username or the voice control endpoint. After a new username, the next sync
only records that account's current marks.

### Start over

**Reset TamaPoke...** at the bottom of the same page starts a new game. It asks
on a second page first, then erases the current game, the farm, the album and
your friends (with their photos and mail), and the board restarts on the starter
screen. It keeps `backup.bin`, `secrets.csv`, Wi-Fi, the chess.com username, the
GO Plus settings, and the language, sound, brightness and clock settings.

- The starter screen still offers **RESTORE** if the card has a backup, but the
  farm, the album and the friend photos are not part of the backup, so they
  can't be recovered.
- Your friends' boards still list you until you pair again on the Meet page.
- The new game's daily backup replaces the old one once a second Pokémon is
  registered. To keep the old one for good, copy `backup.bin` off the card.
