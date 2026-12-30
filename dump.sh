#!/bin/bash
# Read-only flash dump: sudo dump.sh NAME [SIZE]   (SIZE default 0x400000)
# Only uses connect / show_flash / read32; never erases or writes flash.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
name=${1:?usage: dump.sh NAME [SIZE]}; size=${2:-0x400000}
case $name in */*) echo "NAME must not contain /"; exit 1;; esac
umask 077
mkdir -p "$here/dumps"; out="$here/dumps/$name.bin"
[ ! -e "$out" ] || { echo "$out already exists, pick another name"; exit 1; }
part="$out.part"; rm -f "$part"
progress() {
  while sleep 1; do
    n=$(stat -c %s "$part" 2>/dev/null) || continue
    printf '\r  copied %d of %d KB (%d%%) ' $((n/1024)) $((size/1024)) $((n*100/size)) >&2
  done
}
progress & prog=$!
trap 'kill $prog 2>/dev/null || true; [ -z "${SUDO_UID:-}" ] || chown -R "$SUDO_UID:$SUDO_GID" "$here/dumps"' EXIT
trap 'echo; echo "Stopped early. Pull the battery before trying again."; exit 130' INT
"$here/mediatek_flash/mtk_dump" --wait 120 connect show_flash 1 read32 0 "$size" "$part"
kill $prog 2>/dev/null || true; echo
python3 -I - "$part" "$size" <<'PY'
import sys, hashlib
d = open(sys.argv[1], 'rb').read(); want = int(sys.argv[2], 0)
print("size   0x%x (wanted 0x%x)" % (len(d), want))
if len(d) != want: sys.exit("BAD: short dump")
if len(set(d)) < 3: sys.exit("BAD: blank dump")
print("sha256", hashlib.sha256(d).hexdigest())
n = len(d)
while n > 0x10000 and d[:n//2] == d[n//2:n]: n //= 2
print("NOTE: contents repeat, real flash looks like 0x%x" % n if n != len(d) else "no repeat: flash is at least this big")
PY
mv -n "$part" "$out"; echo "DONE: saved $out"
