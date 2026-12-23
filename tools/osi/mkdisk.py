#!/usr/bin/env python3
"""mkdisk.py -- Gmail's .65d disk for the Challenger 1P (fujinet-weather's
osic1p/tools/mkdisk.py, with M.U.L.E.'s overlays).

    mkdisk.py --boot BOOT.BIN --prog24 G24.BIN --prog48 G48.BIN -o OUT.65d

Track 0 is BOOT.BIN (tools/osi/boot.s, which the ROM loads at $0E00). Then
for each layout, 24x24 and then 48x12: its program, and its two overlays
(PROG.1, PROG.2: src/osic1p/ovl.c reads them itself), each on whole tracks,
an OS-65D sector of up to 7 pages a track (8 end too late to step before
the next index, and cost a turn more), so osiemu boots the disk too. The
loader's "FN65" block gets each program's place, and each program's "MOVL"
table each of its overlays' first track and pages, then the program's last
track (where the boot leaves the head).

A .65d holds the bytes the 610's ACIA reads of each track, 2304 to a track,
from the index on, with no gaps (pico/osic1p/tools/mk65d.py in
fujinet-firmware).
"""
import argparse
import sys

TRACK = 2304
PAGE = 256
SECTOR_PAGES = 7
BOOT_AT = 0x0E00
LOAD_AT = 0x1000
MAX_TRACKS = 40
OVERLAYS = 2


def bcd(value):
    return (value // 10) << 4 | value % 10


def sector_track(track, data):
    """An OS-65D track: header, then sector 1 holding data (whole pages)."""
    pages = len(data) // PAGE
    body = bytes([0x43, 0x57, bcd(track), 0x58, 0x76, 0x01, pages]) + data + b"\x47\x53"
    return body + bytes(TRACK - len(body))


def pad(data):
    pages = (len(data) + PAGE - 1) // PAGE
    return data + bytes(pages * PAGE - len(data)), pages


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--boot", required=True)
    parser.add_argument("--prog24", required=True)
    parser.add_argument("--prog48", required=True)
    parser.add_argument("-o", dest="out", required=True)
    args = parser.parse_args()

    loader = bytearray(open(args.boot, "rb").read())
    info = loader.find(b"FN65")
    if info < 0:
        sys.exit("mkdisk: the loader has no FN65 block")

    tracks = []                         # from track 1

    def put(data):
        first = len(tracks) + 1
        data, pages = pad(data)
        for start in range(0, len(data), SECTOR_PAGES * PAGE):
            tracks.append(data[start:start + SECTOR_PAGES * PAGE])
        return first, pages

    pos = info + 4
    report = []
    for path in (args.prog24, args.prog48):
        program = bytearray(pad(open(path, "rb").read())[0])
        prog_track, prog_pages = put(bytes(program))    # (its table: below)
        if prog_pages > 255 or LOAD_AT + prog_pages * PAGE > 0x8000:
            sys.exit("mkdisk: %s doesn't fit at %04X" % (path, LOAD_AT))
        table = program.find(b"MOVL")
        if table < 0:
            sys.exit("mkdisk: %s has no MOVL table" % path)
        sizes = []
        for part in range(1, OVERLAYS + 1):
            data = open("%s.%d" % (path, part), "rb").read()
            first, pages = put(data) if data else (0, 0)
            program[table + 2 + 2 * part:table + 4 + 2 * part] = bytes([first, pages])
            sizes.append(pages)
        # the track the boot leaves the head on: the program's last
        program[table + 8] = prog_track + (prog_pages + SECTOR_PAGES - 1) // SECTOR_PAGES - 1
        # the program again, with its table
        for index, start in enumerate(range(0, len(program), SECTOR_PAGES * PAGE)):
            tracks[prog_track - 1 + index] = bytes(program[start:start + SECTOR_PAGES * PAGE])

        loader[pos:pos + 2] = LOAD_AT.to_bytes(2, "little")
        loader[pos + 2:pos + 4] = LOAD_AT.to_bytes(2, "little")
        loader[pos + 4] = prog_pages
        loader[pos + 5] = prog_track
        pos += 6
        report.append("%s: track %d, %d pages, overlays %s" % (
            path, prog_track, prog_pages, " ".join(str(size) for size in sizes)))

    boot_pages = (len(loader) + PAGE - 1) // PAGE
    track0 = bytes([BOOT_AT >> 8, BOOT_AT & 0xFF, boot_pages]) + bytes(loader)
    image = track0 + bytes(TRACK - len(track0))
    for number, data in enumerate(tracks, start=1):
        image += sector_track(number, data)
    count = len(image) // TRACK
    if count > MAX_TRACKS:
        sys.exit("mkdisk: %d tracks, a disk has %d" % (count, MAX_TRACKS))
    open(args.out, "wb").write(image)
    print("mkdisk: %s: %d tracks\n  %s" % (args.out, count, "\n  ".join(report)))


if __name__ == "__main__":
    main()
