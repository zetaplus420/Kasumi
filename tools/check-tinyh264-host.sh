#!/usr/bin/env bash
set -euo pipefail

HOSTCC="${HOSTCC:-cc}"
command -v "$HOSTCC" >/dev/null 2>&1 || { echo "Host C compiler not found: $HOSTCC" >&2; exit 1; }
readonly REVISION="524a702b6d98f8b9271238fdda9a064a1e6861e7"
readonly WORK="build/tinyh264-host-check"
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
    "$HOSTCC" -std=c99 -O2 -Wall -Wextra -Wno-error \
        -I"$WORK/native" -c "$source" -o "$object"
done

"$HOSTCC" -std=c99 -O2 -Wall -Wextra -Werror \
    -I"$WORK/native" -Iold2ds old2ds/tinyh264_adapter.c old2ds/tinyh264_input_buffer.c \
    tests/tinyh264_armv6_smoke.c "$WORK"/objects/*.o \
    -Wl,--no-undefined -o "$WORK/tinyh264-host-smoke"
"$WORK/tinyh264-host-smoke"
echo "TinyH264 host decoder lifecycle smoke test passed."
