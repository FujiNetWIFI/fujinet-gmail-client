#!/usr/bin/env bash
# zx-shot.sh STEPS [OUT] -- build the ZX Spectrum tape, run it on the FujiNet
# Go Spectrum desktop's core (tools/zx/zxprobe) through a script of steps,
# and keep the log and the pictures.
#
#   tools/zx-shot.sh tools/zx/steps/inbox.steps     canned data (GM_FAKE_DATA)
#   REAL=1 GRANT=~/x/fnconfig.ini tools/zx-shot.sh tools/zx/steps/live.steps
#
# OUT (default build/zxspectrum/run/<steps' name>) gets probe.txt -- the log,
# PASS or FAIL last -- and the pictures as PNG. Env:
#   REAL=1    no canned data: the real GMAIL adapter, which needs GRANT, a
#             FujiNet's fnconfig.ini whose [GoogleDrive] grant this run uses
#   FAIL=N    a canned send that fails with code N (GM_FAKE_SEND_FAIL)
#   MODEL     48k (default) 128k plus2 plus2a plus3
#   NOBUILD=1 reuse the tape the last run built
#   TMO       seconds before the probe is stopped (default 600)
#   FNLIB     libfujinet (default the desktop's tools/fujinet/work/out/libfujinet.so)
#
# Canned runs are offline: the probe runs in `unshare -rn`, with no network.
set -euo pipefail
HERE=$(cd "$(dirname "$0")/.." && pwd)
STEPS=$(realpath -m "$1")
NAME=$(basename "${STEPS%.steps}")
OUT=$(realpath -m "${2:-$HERE/build/zxspectrum/run/$NAME${MODEL:+-$MODEL}}")
FNLIB=$(realpath -m "${FNLIB:-$HOME/Workspace/fujinet-go-spectrum-desktop/tools/fujinet/work/out/libfujinet.so}")
[ -f "$STEPS" ] && [ -f "$FNLIB" ] || { echo "zx-shot.sh: need $STEPS and $FNLIB" >&2; exit 2; }

FLAGS="-DGM_FAKE_DATA"
[ -n "${REAL:-}" ] && FLAGS=""
[ -n "${FAIL:-}" ] && FLAGS="$FLAGS -DGM_FAKE_SEND_FAIL=$FAIL"
TAPDIR=$HERE/build/zxspectrum/tape${REAL:+-real}${FAIL:+-fail$FAIL}
if [ -z "${NOBUILD:-}" ]; then
    ( cd "$HERE" && rm -rf build/gmail/zxspectrum &&
      defoogi make zxspectrum GIT_VERSION=zx ZX_SHOT_FLAGS="$FLAGS" ) > "$HERE/build/zx-shot.log" 2>&1 ||
        { tail -20 "$HERE/build/zx-shot.log"; exit 1; }
    mkdir -p "$TAPDIR"
    cp "$HERE/r2r/zxspectrum/gmail.tap" "$HERE/r2r/zxspectrum/gmail.map" "$TAPDIR/"
    rm -rf "$HERE/build/gmail/zxspectrum" "$HERE/r2r/zxspectrum"
fi
[ -x "$HERE/build/zxspectrum/zxprobe" ] || "$HERE/tools/zx/build.sh"

rm -rf "$OUT"; mkdir -p "$OUT"
cp "$TAPDIR/gmail.tap" "$TAPDIR/gmail.map" "$OUT/"
export MODEL="${MODEL:-}" GRANT="${GRANT:+$(realpath -m "$GRANT")}"
RUN="SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL ${TMO:-600} \
    '$HERE/build/zxspectrum/zxprobe' '$OUT' '$OUT/gmail.map' '$OUT/gmail.tap' '$FNLIB' '$STEPS' \
    > '$OUT/stdout.txt' 2>&1 || true"
if [ -n "${REAL:-}" ]; then
    bash -c "$RUN"
else
    unshare -rn bash -c "ip link set lo up; $RUN"
fi
for f in "$OUT"/*.ppm; do
    [ -e "$f" ] || continue
    magick "$f" "${f%.ppm}.png" && rm -f "$f"
done
tail -n 3 "$OUT/probe.txt"
