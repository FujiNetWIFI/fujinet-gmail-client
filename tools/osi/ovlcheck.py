#!/usr/bin/env python3
"""ovlcheck.py GMAIL.MAP OBJDIR -- the Challenger 1P build's overlays and
memory, checked (M.U.L.E.'s tools/osi/ovlcheck.py).

The two overlays share one window (src/osic1p/gmail.cfg): while one is in,
the other isn't, so code outside an overlay must not call into it, nor one
overlay into the other. This reads the link's map (each module's segments,
each symbol's address) and each object's imports (od65), and fails on any
reference into an overlay from outside it, but for those made only once
their overlay is in:
  ovl.o    the doors (gm_fetch_index, hwm_*, compose_*), which read it in
           first
  ui.o     ui_inbox, ui_inbox_sel, ui_message: the same
  net.o    the fetches' own calls (copy_san, body_*): they run only
           through ovl.o's doors
It also says how full the window, MAIN and LOWBSS are, and how many more
of the message's rows would fit (--stride: a row's bytes).
"""
import os
import re
import subprocess
import sys

ALLOW = {
    "ovl.o": {"_ovl_fetch_index", "_ovl_fetch_body", "_ovl_compose_new",
              "_ovl_compose_reply", "_ovl_compose_forward",
              "_ovl_hwm_load", "_ovl_hwm_flags", "_ovl_hwm_update"},
    "ui.o": {"_list_inbox", "_list_inbox_sel", "_list_message"},
    "net.o": {"_copy_san", "_body_reset", "_body_ingest", "_body_finish"},
}


def main():
    mapfile, objdir = sys.argv[1], sys.argv[2]
    stride = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    text = open(mapfile).read()
    mods = {}                   # module -> its overlay (0: none)
    mod = None
    for line in text.split("Segment list:")[0].splitlines():
        found = re.match(r"^(\S+\.o):\s*$", line) or re.match(r"^(\S+\.lib\(\S+\.o\)):\s*$", line)
        if found:
            mod = found.group(1)
            mods.setdefault(mod, 0)
            continue
        found = re.match(r"^\s+(?:OVERLAY|OV)(\d)\w*\s+Offs=\w+\s+Size=(\w+)", line)
        if found and mod and int(found.group(2), 16):
            mods[mod] = int(found.group(1))
    segs = {}
    for name, start, end in re.findall(r"^(\w+)\s+([0-9A-F]{6})\s+([0-9A-F]{6})\s+[0-9A-F]{6}",
                                       text, re.M):
        segs[name] = (int(start, 16), int(end, 16))
    syms = {}
    for name, addr in re.findall(r"(\S+)\s+([0-9A-F]{6})\s+[A-Z]+",
                                 text.split("Exports list by name:")[1]):
        syms[name] = int(addr, 16)
    # (the link's labels too: the map leaves out symbols nothing imports)
    labels = mapfile[:-4] + ".lbl"
    if os.path.exists(labels):
        for line in open(labels):
            found = re.match(r"al\s+([0-9A-F]+)\s+\.(\S+)", line)
            if found:
                syms.setdefault(found.group(2), int(found.group(1), 16))
    window = syms["__OVL1_START__"]
    top = 0x8000

    where = {}                  # symbol -> the overlay it is in
    for path in mods:
        if ".lib(" in path or not os.path.exists(path) or not mods[path]:
            continue
        out = subprocess.run(["od65", "--dump-exports", path], capture_output=True,
                             text=True).stdout
        for name in re.findall(r'Name:\s+"([^"]+)"', out):
            if name in syms and window <= syms[name] < top:
                where[name] = mods[path]
    bad = []
    for path, ovl in mods.items():
        if ".lib(" in path or not os.path.exists(path):
            continue
        allow = ALLOW.get(os.path.basename(path), set())
        out = subprocess.run(["od65", "--dump-imports", path], capture_output=True,
                             text=True).stdout
        for name in re.findall(r'Name:\s+"([^"]+)"', out):
            if name in where and where[name] != ovl and name not in allow:
                bad.append("%s (overlay %s) -> %s (overlay %d)"
                           % (path, ovl or "none", name, where[name]))

    def used(*names):
        ends = [segs[name][1] for name in names if name in segs]
        return max(ends) + 1 if ends else 0

    room = top - window
    ov1 = used("OVERLAY1", "OV1BSS") - window if "OVERLAY1" in segs else 0
    ov2 = used("OVERLAY2", "OV2BSS") - window if "OVERLAY2" in segs else 0
    stack = syms.get("__STACKSIZE__", 0)
    body = syms.get("__BODYSIZE__", 0)
    main_end = used("CODE", "RODATA", "DATA", "OVLTAB", "BSS")
    main_free = window - body - stack - main_end
    low_end = used("LOWBSS")
    print("ovlcheck: window $%04X (%d bytes): list %d, form %d; MAIN ends $%04X, %d free; "
          "LOWBSS ends $%04X, %d free" % (window, room, ov1, ov2, main_end, main_free,
                                          low_end, 0x0F00 - low_end if low_end else 0x0D00))
    if stride:
        print("ovlcheck: room for %d more rows of %d" % (main_free // stride, stride))
    if bad:
        print("ovlcheck: into an overlay from outside it:\n  " + "\n  ".join(bad))
        sys.exit(1)


if __name__ == "__main__":
    main()
