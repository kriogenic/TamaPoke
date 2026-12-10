#!/bin/bash
# Regenerates the web installer: web/firmware/*.bin, the version in web/manifest.json
# and build/tamapoke-sd.zip (to upload to a GitHub Release).
#
# Compiles HEAD in a clean worktree, so the public firmware doesn't carry
# config_private.h (name, chess.com user, location: it ships with the
# neutral values from config.h) nor uncommitted changes.
# Usage: bash tools/build_web.sh
# Works on Linux, macOS and Windows Git Bash (there, set ARDUINO_CONFIG_FILE if
# arduino-cli uses a non-default config).
# pipefail: if arduino-cli fails (with its output filtered by grep), stop here and don't continue
set -eo pipefail
cd "$(dirname "$0")/.."
ROOT=$PWD
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
TMP=$(mktemp -d)
trap 'git -C "$ROOT" worktree remove --force "$TMP/TamaPoke" >/dev/null 2>&1; rm -rf "$TMP"' EXIT

git worktree add --detach "$TMP/TamaPoke" HEAD >/dev/null
REV=$(git rev-parse --short HEAD)
# the version of the code being compiled (HEAD), not the working directory's, which may carry changes
VER=$(sed -n 's/^#define FW_VERSION "\(.*\)"/\1/p' "$TMP/TamaPoke/TamaPoke.ino")
echo "Compiling $REV (v$VER) without personal settings..."
# paths without the user name: __FILE__ from asserts and libraries ends up in the firmware
MAP="-ffile-prefix-map=$HOME=/home/builder -ffile-prefix-map=/$HOME=/home/builder -ffile-prefix-map=$TMP=/src"
# local names to look for in the firmware afterwards
LOCAL=("$HOME" "$TMP")
NTMP=$TMP  # $TMP as arduino-cli sees it
if command -v cygpath >/dev/null; then
  # Windows (Git Bash): the compiler sees C:/Users/... paths, not /c/Users/...
  WHOME=$(cygpath -m "$HOME"); WTMP=$(cygpath -m -l "$TMP")
  MAP="$MAP -ffile-prefix-map=$WHOME=/home/builder -ffile-prefix-map=$WTMP=/src"
  MAP="$MAP -ffile-prefix-map=$(cygpath -m -s "$TMP")=/src"
  LOCAL+=("$WHOME" "$(cygpath -w "$HOME")" "$WTMP" "$(cygpath -w "$TMP")" "$(cygpath -m -s "$HOME")")
  NTMP=$WTMP
fi
# MSYS2_ARG_CONV_EXCL: Git Bash would otherwise turn the "=/home/builder" maps into Windows path lists
MSYS2_ARG_CONV_EXCL='*' arduino-cli compile --fqbn "$FQBN" --build-path "$NTMP/build" \
  --build-property "compiler.c.extra_flags=$MAP" --build-property "compiler.cpp.extra_flags=$MAP -DFW_BUILD=\"$REV\"" \
  --build-property "compiler.S.extra_flags=$MAP" "$NTMP/TamaPoke" | grep -E 'Sketch uses'
# case-insensitive (Windows paths) and in Python: Git Bash's grep crashes on -i -F
if python3 -c 'import sys
b = open(sys.argv[1], "rb").read().lower()
sys.exit(0 if any(a.lower().encode() in b for a in sys.argv[2:] if a) else 1)' "$TMP/build/TamaPoke.ino.bin" "${LOCAL[@]}"; then
  echo "ERROR: the firmware still carries local paths"; exit 1
fi

# In parts and not the .merged.bin: that one takes the whole 16 MB and would erase the
# NVS (0x9000: game, points, wi-fi) on every update.
B="$TMP/build"
cp "$B/TamaPoke.ino.bootloader.bin" web/firmware/bootloader.bin   # 0x0
cp "$B/TamaPoke.ino.partitions.bin" web/firmware/partitions.bin   # 0x8000
cp "$B/boot_app0.bin"               web/firmware/boot_app0.bin    # 0xe000
cp "$B/TamaPoke.ino.bin"            web/firmware/tamapoke.bin     # 0x10000
# -i.bak works with both GNU and BSD sed
sed -i.bak "s/\"version\": \".*\"/\"version\": \"$VER-fork $REV\"/" web/manifest.json && rm -f web/manifest.json.bak
echo "OK -> web/firmware/ ($(du -h web/firmware/tamapoke.bin | cut -f1)), manifest $VER-fork $REV"

echo "Packing the SD..."
mkdir -p build
rm -f build/tamapoke-sd.zip
if command -v zip >/dev/null; then
  (cd tools/sdcard && zip -q -r -X "$ROOT/build/tamapoke-sd.zip" mons -x '*.DS_Store')
else  # no zip (Windows Git Bash): Python's zipfile
  (cd tools/sdcard && python3 -c 'import os, sys, zipfile
with zipfile.ZipFile(sys.argv[1], "w", zipfile.ZIP_DEFLATED) as z:
    for d, _, fs in os.walk("mons"):
        for f in sorted(fs):
            if f != ".DS_Store":
                z.write(os.path.join(d, f))' "$ROOT/build/tamapoke-sd.zip")
fi
echo "OK -> build/tamapoke-sd.zip ($(du -h build/tamapoke-sd.zip | cut -f1)): upload it as tamapoke-sd.zip to the Release"
