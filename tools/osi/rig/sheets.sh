#!/usr/bin/env bash
# sheets.sh [OUT] -- Checkpoint 1's contact sheets: every screen, in both
# layouts, without colour and in colour (the white page, GM_LOOK 0, and the
# dark one, GM_LOOK 1), on the canned mail (tools/osi/rig/rig.sh). OUT
# (default build/osic1p/checkpoint) gets sheet-LAYOUT-LOOK.png and each
# picture. JOBS rig runs at a time (default 4).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../.." && pwd)
OUT=$(realpath -m "${1:-$REPO/build/osic1p/checkpoint}")
JOBS=${JOBS:-4}
cd "$REPO"
LIB=$REPO/_cache/fujinet-lib-osic1p
build() {   # NAME XFLAGS GM_LOOK [BODY_ROWS_24 BODY_ROWS_48]
    make -s -f tools/osi/build.mk NAME=$1 XFLAGS="$2" GM_LOOK=$3 FNLIB_OSI=$LIB \
        ${4:+BODY_ROWS_24=$4} ${5:+BODY_ROWS_48=$5} > build/osic1p/$1.log 2>&1 ||
        { tail -20 build/osic1p/$1.log; exit 1; }
}
mkdir -p build/osic1p
build sheet "-DGM_FAKE_DATA" 0
build sheetdark "-DGM_FAKE_DATA" 1
build sheetflat "-DGM_FAKE_DATA -DGM_SHOW_FLAT" 0 200 100
build sheetflatdark "-DGM_FAKE_DATA -DGM_SHOW_FLAT" 1 200 100
# the probe once, before the lanes (they'd all build it at once)
[ -x build/osirig/osiprobe ] || python3 -I "$HERE/mkprobe.py" "${OSI:-$HOME/Workspace/fujinet-go-osi-desktop}" build/osirig/osiprobe

rm -rf "$OUT"
mkdir -p "$OUT"
runs=()
for prefs in 0 1 2 3; do runs+=("sheet screens $prefs mono-or-white" "sheetflat flat $prefs mono-or-white"); done
for prefs in 2 3; do runs+=("sheetdark screens $prefs dark" "sheetflatdark flat $prefs dark"); done
lane() {
    set -- $1
    local disk=$1 steps=$2 prefs=$3 look=$4
    local tag=$(( prefs % 2 ? 48 : 24 ))-$([ $prefs -lt 2 ] && echo mono || { [ $look = dark ] && echo dark || echo white; })
    local dir=build/osirig/sheet-$tag-$steps
    DISK=build/osic1p/$disk.65d PREFS=$prefs SECS=400 "$HERE/rig.sh" $dir "$HERE/steps/$steps.steps" > /dev/null
    echo "$tag $steps: $(grep -E '^(PASS|FAIL)' $dir/stdout.txt | tail -1)"
    mkdir -p "$OUT/$tag"
    cp $dir/*.png "$OUT/$tag/" 2>/dev/null || true
}
export -f lane
export HERE OUT
printf '%s\n' "${runs[@]}" | xargs -P "$JOBS" -I{} bash -c 'lane "{}"'

for dir in "$OUT"/*/; do
    tag=$(basename "$dir")
    files=$(find "$dir" -name '*.png' | sort)
    [ -n "$files" ] || continue
    montage $files -tile 4x -geometry 384x288+6+6 -background '#303040' \
        -title "Gmail, Challenger 1P: $tag" -fill white "$OUT/sheet-$tag.png"
done
find "$OUT" -maxdepth 1 -name "sheet-*"
