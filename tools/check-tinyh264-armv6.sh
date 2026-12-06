#!/usr/bin/env bash
set -euo pipefail

CC="${CC:-${DEVKITARM:-/opt/devkitpro/devkitARM}/bin/arm-none-eabi-gcc}"
command -v "$CC" >/dev/null 2>&1 || { echo "ARM compiler not found: $CC" >&2; exit 1; }
readonly REVISION="524a702b6d98f8b9271238fdda9a064a1e6861e7"
readonly WORK="build/tinyh264-armv6-check"
rm -rf "$WORK"
mkdir -p "$WORK"
git -C "$WORK" init -q
git -C "$WORK" remote add origin https://github.com/udevbe/tinyh264.git
git -C "$WORK" fetch -q --depth 1 origin "$REVISION"
git -C "$WORK" checkout -q --detach FETCH_HEAD
python3 "$(dirname "$0")/patch-tinyh264-consumed.py" "$WORK/native"

mkdir -p "$WORK/objects"
for source in "$WORK"/native/*.c; do
    object="$WORK/objects/$(basename "${source%.c}").o"
    "$CC" -std=c99 -O2 -Wall -Wextra -Wno-error \
        -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft \
        -I"$WORK/native" -c "$source" -o "$object"
done

# Compile and link a tiny native caller as well: source-only compilation can
# miss missing symbols or an unusable public decoder API.
"$CC" -std=c99 -O2 -Wall -Wextra -Wno-error \
    -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft \
    -I"$WORK/native" -Iold2ds old2ds/tinyh264_adapter.c old2ds/tinyh264_input_buffer.c \
    tests/tinyh264_armv6_smoke.c "$WORK"/objects/*.o \
    -Wl,--no-undefined -o "$WORK/tinyh264-smoke.elf"

echo "TinyH264 native C sources compile and link for ARMv6K."
