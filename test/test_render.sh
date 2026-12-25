#!/bin/sh
set -eu

BIN="./image2ascii"
TMPDIR="$(mktemp -d)"
trap 'rm -rf "$TMPDIR"' EXIT

"$BIN" test/images/1.bmp -llen 24 -o "$TMPDIR/output.png" >/dev/null
test -s "$TMPDIR/output.png"

header="$(od -An -tx1 -N8 "$TMPDIR/output.png" | tr -d ' \n')"
if [ "$header" != "89504e470d0a1a0a" ]; then
    echo "Invalid PNG signature" >&2
    exit 1
fi

"$BIN" test/images/1.bmp -llen 24 \
    -font assets/fonts/AdwaitaMonoNerdFont-Bold.ttf \
    -o "$TMPDIR/custom-font.png" >/dev/null
test -s "$TMPDIR/custom-font.png"

"$BIN" test/images/1.bmp -llen 24 -o "$TMPDIR/" >/dev/null
test -s "$TMPDIR/ascii-art.png"

"$BIN" test/images/1.bmp -s -edge 64 >"$TMPDIR/edge.txt"
test -s "$TMPDIR/edge.txt"

"$BIN" test/images/1.bmp -s -color >"$TMPDIR/color.txt"
grep -F -q "$(printf '\033[38;2;')" "$TMPDIR/color.txt"

"$BIN" test/images/1.bmp -s -color -o "$TMPDIR/color.png" >/dev/null
test -s "$TMPDIR/color.png"

"$BIN" test/images/1.bmp -s -fg 255,255,255 -bg 20,20,40 >"$TMPDIR/fixed.txt"
grep -F -q "$(printf '\033[38;2;255;255;255m')" "$TMPDIR/fixed.txt"
grep -F -q "$(printf '\033[48;2;20;20;40m')" "$TMPDIR/fixed.txt"

"$BIN" test/images/1.bmp -s -truecolor -o "$TMPDIR/truecolor.png" >/dev/null
test -s "$TMPDIR/truecolor.png"

"$BIN" -o "$TMPDIR/order.png" -fg 255,255,255 -s test/images/1.bmp -bg 20,20,40 >/dev/null
test -s "$TMPDIR/order.png"

"$BIN" -edge 64 -o "$TMPDIR/edge.png" test/images/1.bmp -s >/dev/null
test -s "$TMPDIR/edge.png"

"$BIN" -edge test/images/1.bmp -o "$TMPDIR/edge-first.png" -s >/dev/null
test -s "$TMPDIR/edge-first.png"

echo "All PNG rendering tests passed."
