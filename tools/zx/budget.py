#!/usr/bin/env python3
"""budget.py MAP --body ADDR --rows N --body-top ADDR [--top ADDR]

The ZX Spectrum build's two budgets (see CFLAGS_EXTRA_ZXSPECTRUM in the
Makefile): code, data and BSS from 8000h have to end by TOP (default FE00h:
the stack keeps what is left under FF58h), and gm_body, BODY_ROWS rows of
BODY_COLS + 1 at GM_BODY_AT, has to end by BODY_TOP, where the font's copy
starts.
"""
import argparse
import re
import sys

STRIDE = 33                     # BODY_COLS + 1


def read_map(path):
    symbols = {}
    with open(path) as handle:
        for line in handle:
            match = re.match(r'(\S+)\s*=\s*\$([0-9A-Fa-f]+)\s*;', line)
            if match:
                symbols[match.group(1)] = int(match.group(2), 16)
    return symbols


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('map')
    parser.add_argument('--body', type=lambda text: int(text, 0), required=True)
    parser.add_argument('--rows', type=int, required=True)
    parser.add_argument('--body-top', type=lambda text: int(text, 0), required=True)
    parser.add_argument('--top', type=lambda text: int(text, 0), default=0xFE00)
    args = parser.parse_args()

    symbols = read_map(args.map)
    end = symbols.get('__BSS_END_tail')
    code = symbols.get('__CODE_END_tail')
    if end is None:
        sys.exit('budget.py: no __BSS_END_tail in ' + args.map)
    body_end = args.body + args.rows * STRIDE
    failed = False
    print('budget.py: program 8000h-%04Xh (code to %04Xh), %d bytes under %04Xh'
          % (end, code or 0, args.top - end, args.top))
    if end > args.top:
        print('budget.py: BSS ends %d bytes past %04Xh' % (end - args.top, args.top))
        failed = True
    print('budget.py: gm_body %04Xh-%04Xh (%d rows), %d bytes under %04Xh'
          % (args.body, body_end, args.rows, args.body_top - body_end, args.body_top))
    if body_end > args.body_top:
        print('budget.py: gm_body runs %d bytes past %04Xh' % (body_end - args.body_top, args.body_top))
        failed = True
    sys.exit(1 if failed else 0)


main()
