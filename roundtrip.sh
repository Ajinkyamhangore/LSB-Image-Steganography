#!/bin/sh
set -eu

root=$(CDPATH= cd "$(dirname "$0")/.." && pwd)
program="$root/lsb_steg"
cover="$root/beautiful.bmp"
note="$root/note.txt"
work=$(mktemp -d)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
cd "$work"

expect_error()
{
    message=$1
    shift
    if "$@" > rejection.log 2>&1; then
        echo "Unexpected success: $*" >&2
        exit 1
    fi
    if ! grep -F "$message" rejection.log >/dev/null; then
        cat rejection.log >&2
        exit 1
    fi
}

"$program" -e "$cover" "$note"
"$program" -d steged_img.bmp
cmp "$note" decoded.txt
test "$(wc -c < "$cover")" -eq "$(wc -c < steged_img.bmp)"
echo "PASS  Sample note and default output names"

printf '\000\001\177\200\376\377\015\012' > bytes.bin
"$program" -e "$cover" bytes.bin marked.bmp -p LAB
"$program" -d marked.bmp recovered -p LAB
cmp bytes.bin recovered.bin
echo "PASS  Binary bytes, custom marker and restored extension"

expect_error "Signature mismatch" "$program" -d marked.bmp wrong.bin -p BAD
test ! -e wrong.bin
echo "PASS  Incorrect marker rejected"

expect_error "Signature mismatch" "$program" -d "$cover" plain.txt
test ! -e plain.txt
echo "PASS  Original picture rejected by the decoder"

: > empty.txt
expect_error "secret file is empty" "$program" -e "$cover" empty.txt empty.bmp
test ! -e empty.bmp
echo "PASS  Empty note rejected"

cp "$cover" large.bin
expect_error "Image too small" "$program" -e "$cover" large.bin small.bmp
test ! -e small.bmp
echo "PASS  Oversized message rejected"

printf 'Keep this content' > protected.txt
cp protected.txt expected.txt
expect_error "already exists" "$program" -d steged_img.bmp protected.txt
cmp expected.txt protected.txt
echo "PASS  Existing output preserved"
