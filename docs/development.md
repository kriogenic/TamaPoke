# Development

```bash
./test/run_tests.sh            # host tests (C++)
python3 test/test_tools.py     # sketch and tool checks
python3 tools/test_i18n_formats.py
```

- Chinese, Japanese and Korean font: `tools/make_zh_font.py` builds `zhfont.h`
  from the WenQuanYi BDF files in the U8g2 repository (`tools/font/bdf`), with
  only the characters that are actually drawn. Run it again after adding Chinese,
  Japanese or Korean text.
- Region pictures: `tools/make_regions.py` builds `regions.h` and the `bgN.bin`
  backgrounds from `tools/assets/regions_source.png`.
- Pokédex data: generated from PokéAPI (`tools/gen_dex*.py`).
- Serial console at 115200 baud for debugging, for example `HEALTH`, `STATS`,
  `SHOT` (screen dump), `WX`, `SYNC`.
- Before publishing, `tools/privacy_check.py` scans what would be uploaded for
  the values in `config_private.h` and an optional local `.privacy_denylist`.
  It can run as a `pre-push` hook.
- Website: `website/` is a Next.js static site (`npm ci && npm run build`, output
  in `website/out`). The Website workflow publishes it to GitHub Pages together
  with the installer (`web/`). Its tournament uses a port of `sport.h`: after
  changing `sport.h`, run `bash website/scripts/check-sport.sh` to compare the two.
- CI doesn't run for changes that only touch `website/`, `web/`, `docs/` or
  Markdown files.

## Web installer and releases

The installer firmware in `web/firmware/` and the SD zip are built from the
committed `HEAD`, without `config_private.h` (see [`web/README.md`](../web/README.md)):

```bash
bash tools/build_web.sh
```

Commit `web/`, push, and upload `build/tamapoke-sd.zip` as `tamapoke-sd.zip` to
a new GitHub Release: the installer and the docs link to the latest one.
The Website workflow (`.github/workflows/pages.yml`) publishes the site and the
installer to GitHub Pages on every push to `mods` that touches them.
