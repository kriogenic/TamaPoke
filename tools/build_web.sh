#!/bin/bash
# Regenerates the web installer: web/firmware/*.bin, the version in web/manifest.json
# and build/tamapoke-sd.zip (to upload to a GitHub Release).
#
# Compiles HEAD in a clean worktree, so the public firmware doesn't carry
# config_private.h (name, chess.com user, location: it ships with the
# neutral values from config.h) nor uncommitted changes.
# Usage: bash tools/build_web.sh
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
arduino-cli compile --fqbn "$FQBN" --build-path "$TMP/build" \
  --build-property "compiler.c.extra_flags=$MAP" --build-property "compiler.cpp.extra_flags=$MAP -DFW_BUILD=\"$REV\"" \
  --build-property "compiler.S.extra_flags=$MAP" "$TMP/TamaPoke" | grep -E 'Sketch uses'
if LC_ALL=C grep -q -a -e "$HOME" -e "$TMP" "$TMP/build/TamaPoke.ino.bin"; then
  echo "ERROR: the firmware still carries local paths"; exit 1
fi

# In parts and not the .merged.bin: that one takes the whole 16 MB and would erase the
# NVS (0x9000: game, points, wi-fi) on every update.
B="$TMP/build"
cp "$B/TamaPoke.ino.bootloader.bin" web/firmware/bootloader.bin   # 0x0
cp "$B/TamaPoke.ino.partitions.bin" web/firmware/partitions.bin   # 0x8000
cp "$B/boot_app0.bin"               web/firmware/boot_app0.bin    # 0xe000
cp "$B/TamaPoke.ino.bin"            web/firmware/tamapoke.bin     # 0x10000
sed -i '' "s/\"version\": \".*\"/\"version\": \"$VER-fork $REV\"/" web/manifest.json
echo "OK -> web/firmware/ ($(du -h web/firmware/tamapoke.bin | cut -f1)), manifest $VER-fork $REV"

echo "Empaquetando la SD..."
echo "Packing the SD..."
rm -f build/tamapoke-sd.zip
(cd tools/sdcard && zip -q -r -X "$ROOT/build/tamapoke-sd.zip" mons -x '*.DS_Store')
echo "OK -> build/tamapoke-sd.zip ($(du -h build/tamapoke-sd.zip | cut -f1)): upload it as tamapoke-sd.zip to the Release"
