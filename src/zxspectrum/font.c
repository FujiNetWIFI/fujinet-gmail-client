/*
 * The ROM's font, copied into RAM.
 *
 * The character set is at 3D00h in the 48 BASIC ROM and in no other
 * Spectrum ROM: the 128's editor ROM, the +2's and the +3's first three
 * hold code there. A tape started from 128 BASIC can find either ROM paged
 * in, so the copy looks first and pages only when the font isn't there --
 * which is never on a 48K, the one machine where a write to 7FFDh would
 * tell the FujiNet card it was a 128K.
 *
 * Paging goes through the ROM's own copies of the two ports, BANKM (5B5Ch)
 * and BANK678 (5B67h). 7FFDh's bit 4 is the 48 BASIC ROM on a 128K or +2;
 * a +2A or +3 needs 1FFDh's bit 2 as well, and 1FFDh is written only when
 * 7FFDh alone didn't do it, because a 128K decodes a write to 1FFDh as one
 * to 7FFDh.
 *
 * Two code points the Spectrum spends on its own symbols, the pound sign
 * at 60h and the up arrow at 5Eh, get ASCII's backquote and caret instead:
 * mail is ASCII, and a "^" in it should look like one.
 */

#include <string.h>
#include <arch/z80.h>
#include <intrinsic.h>

#include "../gmail.h"
#include "platform.h"

#define ROM_FONT    ((const unsigned char *) 0x3D00)
#define BANKM       (*(volatile unsigned char *) 0x5B5C)
#define BANK678     (*(volatile unsigned char *) 0x5B67)

/* '!' and 'A' as the 48 BASIC ROM draws them. */
static const unsigned char font_mark[16] = {
    0x00, 0x10, 0x10, 0x10, 0x10, 0x00, 0x10, 0x00,
    0x00, 0x3C, 0x42, 0x42, 0x7E, 0x42, 0x42, 0x00
};

static const unsigned char caret_glyph[8] = {
    0x00, 0x08, 0x14, 0x22, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char grave_glyph[8] = {
    0x00, 0x10, 0x08, 0x04, 0x00, 0x00, 0x00, 0x00
};

static unsigned char font_here(void)
{
    return (unsigned char) (memcmp(ROM_FONT + 8, font_mark, 8) == 0
                         && memcmp(ROM_FONT + 33 * 8, font_mark + 8, 8) == 0);
}

unsigned char font_load(void)
{
    unsigned char found = 1;
    unsigned char port7f, port1f;

    if (font_here()) {
        memcpy(zx_font, ROM_FONT, sizeof(zx_font));
    } else {
        port7f = BANKM;
        port1f = BANK678;

        intrinsic_di();
        z80_outp(0x7FFD, (unsigned char) (port7f | 0x10));
        if (!font_here()) {
            z80_outp(0x1FFD, (unsigned char) (port1f | 0x04));
            if (!font_here())
                found = 0;
            if (found)
                memcpy(zx_font, ROM_FONT, sizeof(zx_font));
            z80_outp(0x1FFD, port1f);
        } else {
            memcpy(zx_font, ROM_FONT, sizeof(zx_font));
        }
        z80_outp(0x7FFD, port7f);
        intrinsic_ei();
    }

    memcpy(zx_font + (0x5E - 0x20) * 8, caret_glyph, 8);
    memcpy(zx_font + (0x60 - 0x20) * 8, grave_glyph, 8);
    return found;
}
