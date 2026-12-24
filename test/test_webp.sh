#!/bin/sh
set -eu

BIN="./image2ascii"
TMPDIR="$(mktemp -d)"
trap 'rm -rf "$TMPDIR"' EXIT

# 1. Lossless WebP matches BMP output byte-for-byte
"$BIN" test/images/1.bmp -llen 40 > "$TMPDIR/bmp.txt"
"$BIN" test/images/1.webp -llen 40 > "$TMPDIR/webp.txt"
diff -u "$TMPDIR/bmp.txt" "$TMPDIR/webp.txt"

# 2. RGBA WebP with alpha channel decodes and renders expected light/dark regions
"$BIN" test/images/alpha.webp -llen 24 > "$TMPDIR/alpha.txt"
alpha_lines="$(wc -l < "$TMPDIR/alpha.txt")"
if [ "$alpha_lines" -ne 12 ]; then
    echo "Expected 12 lines for 48x48 alpha.webp at -llen 24, got $alpha_lines" >&2
    exit 1
fi
grep -q '@' "$TMPDIR/alpha.txt"
grep -q ' ' "$TMPDIR/alpha.txt"

# 3. Uppercase .WEBP extension is accepted
cp test/images/1.webp "$TMPDIR/UPPER.WEBP"
"$BIN" "$TMPDIR/UPPER.WEBP" -llen 40 > "$TMPDIR/upper.txt"
diff -u "$TMPDIR/webp.txt" "$TMPDIR/upper.txt"

# 4. Saliency option works on WebP
"$BIN" test/images/1.webp -llen 40 -sal 128 > "$TMPDIR/sal.txt"
test -s "$TMPDIR/sal.txt"

# 5. Corrupt .webp fails cleanly with exit code 4
printf 'RIFF\0\0\0\0WEBPbad!' > "$TMPDIR/corrupt.webp"
set +e
"$BIN" "$TMPDIR/corrupt.webp" -s > /dev/null 2>&1
rc=$?
set -e
if [ "$rc" -ne 4 ]; then
    echo "Expected exit code 4 for corrupt webp, got $rc" >&2
    exit 1
fi

# 6. Existing JPEG format still works
"$BIN" examples/images/2.jpeg -s > "$TMPDIR/jpeg.txt"
test -s "$TMPDIR/jpeg.txt"

echo "All WebP tests passed."
