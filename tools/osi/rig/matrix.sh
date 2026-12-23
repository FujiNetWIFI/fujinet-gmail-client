#!/usr/bin/env bash
# matrix.sh [JOBS] -- every rig test, in every layout and colour that
# matters to it (tools/osi/rig/rig.sh), JOBS at a time (default 4): the
# canned disk (fake), the failing send's (fail), the product disk offline
# (gmail: the real transport, no grant), the timing build (time). Builds
# them first. Prints a line a run, PASS or FAIL; build/osirig/mx-* hold
# each run's log and pictures.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../.." && pwd)
JOBS=${1:-4}
cd "$REPO"
LIB=$REPO/_cache/fujinet-lib-osic1p
mk() { make -s -f tools/osi/build.mk NAME=$1 XFLAGS="$2" FNLIB_OSI=$LIB ${3:-} > build/osic1p/$1.log 2>&1 ||
       { tail -20 build/osic1p/$1.log; exit 1; }; }
mkdir -p build/osic1p
mk fake "-DGM_FAKE_DATA"
mk fail "-DGM_FAKE_DATA -DGM_FAKE_SEND_FAIL=212"
mk time "-DGM_FAKE_DATA -DGM_TIMING" "BODY_ROWS_24=240 BODY_ROWS_48=120"   # (its counters are resident)
make -s osic1p > build/osic1p/gmail.log 2>&1 || { tail -20 build/osic1p/gmail.log; exit 1; }
[ -x build/osirig/osiprobe ] || python3 -I "$HERE/mkprobe.py" "${OSI:-$HOME/Workspace/fujinet-go-osi-desktop}" build/osirig/osiprobe
runs=()
for p in 0 1 2 3; do
    runs+=("fake smoke $p" "fake m2-compose $p" "fake m2-quit $p" "fail m2-fail $p" "time m3-taps $p")
done
runs+=("fake m2-read 0" "fake m2-read 2" "fake keys 2" "fake keys 3" "r2r/osic1p/gmail m2-real 0" "r2r/osic1p/gmail m2-real 3")
lane() {
    set -- $1
    local disk=$1 steps=$2 prefs=$3 path
    case $disk in r2r/*) path=$disk.65d ;; *) path=build/osic1p/$disk.65d ;; esac
    local dir=build/osirig/mx-$(basename $disk)-$steps-$prefs
    DISK=$path PREFS=$prefs SECS=400 "$HERE/rig.sh" $dir "$HERE/steps/$steps.steps" > /dev/null 2>&1 || true
    printf '%-34s %s\n' "$(basename $disk) $steps $prefs" "$(grep -E '^(PASS|FAIL)' $dir/stdout.txt 2>/dev/null | tail -1)"
}
export -f lane
export HERE
printf '%s\n' "${runs[@]}" | xargs -P "$JOBS" -I{} bash -c 'lane "{}"'
