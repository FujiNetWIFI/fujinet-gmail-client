#!/usr/bin/env bash
# rig.sh OUT STEPS -- Gmail on the Challenger 1P with the FujiNet card, in
# FujiNet Go OSI's headless runner (tools/osi/rig/mkprobe.py: the emulated
# C1P, the card and the in-process FujiNet, with steps to hold keys and read
# memory). In real time (the runner's pace). (fujinet-weather's
# osic1p/rig/rig.sh.)
#
# The runner boots CONFIG from the card, which mounts the disk from the SD
# folder (boot.inc); then STEPS, a steps file: "@/" in it is OUT/, "@sym@"
# a C symbol's address (from the layout's labels, NAME-LAYOUT/gmail.lbl).
# Screenshots go to OUT as PNG.
#
# Env:
#   DISK    the disk (default build/osic1p/fake.65d: `make -f
#           tools/osi/build.mk XFLAGS=-DGM_FAKE_DATA NAME=fake`, the canned
#           inbox; its maps are build/osic1p/NAME-24 and -48)
#   PREFS   CONFIG's saved screen: 0 24x24 (default), 1 48x12, 2 24x24 in
#           colour, 3 48x12 in colour (the 630 board is always there)
#   SECS    the run's limit (default 300)
#   REAL    1: the real network (no namespace), for a disk built without
#           GM_FAKE_DATA; GRANT is then a FujiNet fnconfig.ini whose Google
#           grant the run's FujiNet uses
#   OSI     the desktop's tree (default ~/Workspace/fujinet-go-osi-desktop,
#           built in build-gnome)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../.." && pwd)
OUT=$(realpath -m "${1:?usage: tools/osi/rig/rig.sh OUT STEPS}")
STEPS=$(realpath "${2:?usage: tools/osi/rig/rig.sh OUT STEPS}")
DISK=$(realpath -m "${DISK:-$REPO/build/osic1p/fake.65d}")
OSI=${OSI:-$HOME/Workspace/fujinet-go-osi-desktop}
PREFS=${PREFS:-0}
SECS=${SECS:-300}
PROBE=$REPO/build/osirig/osiprobe
if [ ! -x "$PROBE" ] || [ "$HERE/mkprobe.py" -nt "$PROBE" ]; then
    mkdir -p "$(dirname "$PROBE")"
    python3 -I "$HERE/mkprobe.py" "$OSI" "$PROBE.tmp$$" && mv -f "$PROBE.tmp$$" "$PROBE"
fi
[ -f "$DISK" ] || { echo "rig.sh: no $DISK (tools/osi/build.mk)" >&2; exit 2; }
LAYOUT=$(( PREFS % 2 ? 48 : 24 ))
NAME=$(basename "$DISK" .65d)
MAP=$(dirname "$DISK")/$NAME-$LAYOUT/gmail.map
[ -f "$MAP" ] || MAP=$REPO/build/osic1p/gmail-$LAYOUT/gmail.map
rm -rf "$OUT"
mkdir -p "$OUT/data/fujinet/SD/FujiNet"
cp "$DISK" "$OUT/gmail.65d"
if [ -n "${REAL:-}" ]; then
    [ -f "${GRANT:-}" ] || { echo "rig.sh: REAL=1 needs GRANT=fnconfig.ini" >&2; exit 2; }
    cp "$GRANT" "$OUT/data/fujinet/fnconfig.ini"
fi

{
    cat "$HERE/boot.inc"
    cat "$STEPS"
} | sed "s|@/|$OUT/|g" > "$OUT/steps.in"
python3 -I - "${MAP%.map}.lbl" "$OUT/steps.in" "$OUT/steps" <<'PY'
import re, sys
syms = {}                       # (the labels: the map leaves out what no module imports)
for line in open(sys.argv[1]):
    found = re.match(r"al\s+([0-9A-F]+)\s+\.(\S+)", line)
    if found:
        syms[found.group(2)] = int(found.group(1), 16)
        if found.group(2).startswith("_"):
            syms[found.group(2)[1:]] = int(found.group(1), 16)
text = open(sys.argv[2]).read()
def sub(m):
    if m.group(1) not in syms:
        sys.exit("rig.sh: no symbol %s in the map" % m.group(1))
    return "%04X" % (syms[m.group(1)] + int(m.group(2) or 0))
open(sys.argv[3], "w").write(re.sub(r"@([A-Za-z_][A-Za-z0-9_]*)(?:\+(\d+))?@", sub, text))
PY

FNLIB=$OSI/tools/fujinet/work/out/libfujinet.so
TMO=$(( SECS + 120 ))
export OUT PROBE FNLIB PREFS TMO
run() {
    [ -n "${REAL:-}" ] || ip link set lo up
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL "$TMO" \
        "$PROBE" --data "$OUT/data" --fujinet-lib "$FNLIB" --set card_prefs="$PREFS" \
        --set enable_gamepad=0 --set enable_audio=0 --import "$OUT/gmail.65d" \
        --steps "$OUT/steps" > "$OUT/stdout.txt" 2>&1 || true
    echo "exit" >> "$OUT/stdout.txt"
}
export -f run
if [ -n "${REAL:-}" ]; then
    bash -c run
else
    unshare -rn bash -c run
fi
for f in "$OUT"/*.ppm; do
    [ -e "$f" ] || continue
    magick "$f" -filter point -resize 768x576! "${f%.ppm}.png" && rm -f "$f"
done
grep -E "^(PASS|FAIL)" "$OUT/stdout.txt" | tail -n 5
