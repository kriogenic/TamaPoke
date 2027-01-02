<div align="center">

<img src="docs/banner.png" alt="TamaPoke on the round screen: standby clock, pet card, main screen at night, Pokédex region cover and shop" width="100%">

# TamaPoke + Pokémon GO Plus

A gentle Pokémon virtual pet that is also a **Pokémon GO Plus**.<br>
Walk with it in your pocket: it catches Pokémon and spins PokéStops for you, and your pet cheers along.

[![Pokémon GO Plus](https://img.shields.io/badge/Pok%C3%A9mon%20GO-Plus%20built%20in-2E7DD7)](docs/pokemon-go-plus.md)
[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://kriogenic.github.io/TamaPoke/web/)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#features)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)](docs/hardware.md)

**[GO Plus](docs/pokemon-go-plus.md)** · **[Features](#features)** · **[Get started](#get-started)** · **[How to play](docs/gameplay.md)** · **[Docs](#documentation)**

<a href="https://kriogenic.github.io/TamaPoke/#build"><img src="docs/demo.gif" alt="The real board in its case: turned in the hand, then a tap wakes it and the pet walks around" width="360"></a>

</div>

A Pokémon virtual pet for the **Waveshare ESP32-S3-Touch-AMOLED-1.75** (round
466×466 AMOLED with touch), with a Pokémon GO Plus emulator built into the same
firmware: one board, no second device.

> **Personal, non-commercial fan project.** The code is CC BY-NC-SA 4.0 (no
> selling it or devices that run it). The sprites come
> from PMD SpriteCollab (CC BY-NC 4.0). Pokémon is © Nintendo / Creatures /
> GAME FREAK / The Pokémon Company, and Pokémon GO belongs to its owners; this
> project isn't affiliated with or endorsed by them. See [Credits](#credits) and [License](#license).

## Pokémon GO Plus

The board pretends to be a Pokémon GO Plus over Bluetooth (a port of
[pgpemu](https://github.com/spezifisch/pgpemu)). With the Pokémon GO app
connected, it throws Poké Balls and spins PokéStops on its own while you walk.

1. Put `secrets.csv` with the keys of **a real Go Plus you own** in the root of
   the SD card.
2. Swipe left on the main screen, tap **GO PLUS** and switch it **ON**.
3. Connect it from the Pokémon GO app.

Catches make the pet happier and earn a capped trickle of points (1 per 5
catches or spins, at most 6 a day), and spins sometimes bring an item. It's off
by default, costs battery while it's on (no light sleep), and switches itself
off after 5 minutes with no phone.

**[Full guide: setup, the page, rewards, battery and privacy →](docs/pokemon-go-plus.md)**

## Features

| | |
|---|---|
| Pokémon GO Plus | auto-catch and auto-spin with your phone, feeding the pet's mood and earning points |
| Species | Gen 1-9 (1025), one Pokédex page per region |
| Languages | 9: English, Simplified Chinese, Spanish, French, German, Italian, Portuguese, Japanese, Korean, with the official Pokémon, gym leader and badge names of each |
| Growing up | evolution by age with levels that match it, a day of Mega Evolution, natures, sickness, abilities, no battles |
| Points | chess.com games, Pokémon GO Plus, steps (also from an iPhone), hockey practice, region rewards → shop and fun |
| Tournament | eleven events against two random Pokémon, played by stats and type, no fighting |
| Gyms | 8 gyms per region (72), 3-on-3 team events against the leaders, badges, Elite Four and Champion |
| Fun | orchard, fishing, mining and treasure hunts by type |
| Friends | put two boards side by side to become friends: play together, gifts, trades, photos, races; when apart, visits, postcards, gifts and invites to stay for a day, a sleepover or a work day (all encrypted) |
| World | real weather, sunrise/sunset, seasons, holidays, region landscapes |
| Extras | standby clock, NTP time, SD backup, optional Stack-chan control |

## Get started

1. **Flash it:** open the **[web installer](https://kriogenic.github.io/TamaPoke/web/)**
   in Chrome or Edge on a computer and plug the board in. No Arduino needed.
2. **SD card:** copy the `mons` folder from `tamapoke-sd.zip` on the
   [latest release](https://github.com/kriogenic/TamaPoke/releases/latest) to a
   FAT32 microSD card (plus `secrets.csv` for the Go Plus).
3. **Wi-Fi:** swipe down to settings and tap **Wi-Fi**.

Updating from the installer **without** ticking "Erase device" keeps your pet.
To build it yourself, see [Build and flash](docs/install.md#build-with-arduino).

## Documentation

| | |
|---|---|
| [Pokémon GO Plus](docs/pokemon-go-plus.md) | setup, `secrets.csv`, the page, rewards, battery, privacy, console |
| [Build and flash](docs/install.md) | web installer, Arduino build, personal settings, SD card, Wi-Fi |
| [Hardware](docs/hardware.md) | the board, battery, speaker and the 3D-printed case |
| [How to play](docs/gameplay.md) | screens, care, growing up, points and shop, Pokédex, tournament, gyms, friends, world |
| [Items](docs/items.md) | what every item does, where it comes from and the odds |
| [chess.com points](docs/chess-points.md) | how real chess games turn into points |
| [Stack-chan / xiaozhi](docs/stack-chan.md) | optional voice control |
| [Development](docs/development.md) | tests, tools, website, installer and releases |
| [Changelog](CHANGELOG.md) | firmware history |

## Where it comes from

- [socquique/TamaPoke](https://github.com/socquique/TamaPoke) by Quique
  Tortosa: the original Gen 1 pet.
- [Mu-Muu/TamaPoke](https://github.com/Mu-Muu/TamaPoke): a slower, gentler
  life sim on top of it, built around **chess.com**. Mu-Muu made it for their
  daughter: the chess games she plays turn into points for her pet (see
  [chess.com points](docs/chess-points.md)). Almost everything in the pet comes
  from there.
- This fork adds the **Pokémon GO Plus**.

## Credits

- Original project: [socquique/TamaPoke](https://github.com/socquique/TamaPoke)
  by Quique Tortosa and contributors.
- The pet as it is here: [Mu-Muu/TamaPoke](https://github.com/Mu-Muu/TamaPoke).
- Sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
  (CC BY-NC 4.0; per-sprite credits in its `tracker.json`).
- Species data and names: [PokéAPI](https://pokeapi.co).
- Chinese, Japanese and Korean font: WenQuanYi Bitmap Song, from the
  [U8g2](https://github.com/olikraus/u8g2) repository.
- Badge names in other languages: WikiDex, Poképédia, PokéWiki, Pokémon Central
  Wiki, the Korean Pokémon Wiki (Fandom) and Bulbapedia.
- Weather data by [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0).
- Chess data from the [chess.com Published-Data API](https://www.chess.com/news/view/published-data-api).
- Pokémon GO Plus emulation: a port of [pgpemu](https://github.com/spezifisch/pgpemu) by Yohanes
  Nugroho and spezifisch (BSD 3-clause; notice in `CREDITS.md`).
- Libraries: Arduino_GFX (moononournation), SensorLib and XPowersLib (Lewis
  He), U8g2 (olikraus), ArduinoJson (Benoît Blanchon), WebSockets (Markus
  Sattler).
- Region landscapes: AI-generated for Mu-Muu's fork.

## License

- Code: CC BY-NC-SA 4.0, see [LICENSE](LICENSE), the same license the original
  project uses since its v1.22: you may share and change it and build your own
  boards, but not sell it or devices that run it, and changed versions keep
  this license. Earlier releases of Mu-Muu's fork were MIT and stay MIT, and so do
  the parts that came from the MIT-licensed upstream v1.18.
- Sprites (`tools/sdcard/mons`): CC BY-NC 4.0, from PMD SpriteCollab. Don't
  use them commercially.
- Upstream's 3D case on MakerWorld: CC BY-NC-SA. The 3D model on the website
  (`website/public/models/tamapoke_case.glb`) is made from it, under the same
  license; see [website/case3d](website/case3d/README.md).
- Pokémon names and characters belong to their owners.
