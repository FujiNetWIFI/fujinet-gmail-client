/*
 * ZX Spectrum backend -- internal interface shared by the files in this
 * directory. The portable half talks to us only through ../gmail.h.
 *
 * The screen is the Spectrum's own: a 256x192 bitmap at 4000h and one
 * attribute byte per 8x8 cell at 5800h -- ink, paper, BRIGHT and FLASH.
 * Each cell has two colours and no more, which is the rule every picture
 * here is drawn to. Text is the ROM's font, copied to RAM at start-up
 * (font.c), and bold is that font ORed with itself a pixel to the right.
 *
 * The look is today's Gmail on the web: a white page, the four-colour M
 * and "Gmail" at the top left, unread mail in bold on white, read mail on
 * a grey row, the selection in light blue. The Spectrum's normal white is
 * a light grey next to its BRIGHT white, which is the read row; its cyan is
 * the nearest thing to Gmail's light blue.
 */

#ifndef ZX_PLATFORM_H
#define ZX_PLATFORM_H

#define SCR_COLS        32
#define SCR_ROWS        24

/* ------------------------------------------------------------------ */
/* Colour                                                              */
/* ------------------------------------------------------------------ */

#define ZX_BLACK        0
#define ZX_BLUE         1
#define ZX_RED          2
#define ZX_MAGENTA      3
#define ZX_GREEN        4
#define ZX_CYAN         5
#define ZX_YELLOW       6
#define ZX_WHITE        7

/* No cast to unsigned char here: sccz80 keeps a constant's char type
   through a later | STY_BOLD and drops the bit. */
#define ATTR(ink, paper)    ((ink) | ((paper) << 3))
#define BRIGHT          0x40
#define FLASH           0x80

/*
 * A style is an attribute byte, with STY_BOLD above it for text drawn in
 * the bold font and STY_RULE for a one-pixel rule along the top of the
 * cells. The ROM font leaves every glyph's top pixel row blank (but the
 * copyright sign's, which never reaches the screen), so the rule never
 * touches the text under it.
 */
#define STY_BOLD        0x100
#define STY_RULE        0x200

#define A_PAGE          (ATTR(ZX_BLACK, ZX_WHITE) | BRIGHT)
#define A_READ          ATTR(ZX_BLACK, ZX_WHITE)
#define A_SEL           (ATTR(ZX_BLACK, ZX_CYAN) | BRIGHT)
#define A_META          (ATTR(ZX_BLUE, ZX_WHITE) | BRIGHT)
#define A_ALERT         (ATTR(ZX_RED, ZX_WHITE) | BRIGHT)
#define A_TITLE         (ATTR(ZX_WHITE, ZX_BLACK) | BRIGHT)

/* Key caps in the hint rows: the key in reverse, its meaning beside it. */
#define A_CAP           (ATTR(ZX_WHITE, ZX_BLACK) | BRIGHT)
#define A_CAP_SEND      (ATTR(ZX_WHITE, ZX_BLUE) | BRIGHT)
#define A_CAP_NEW       (ATTR(ZX_WHITE, ZX_RED) | BRIGHT)

/* A solid cell of `ink`, with nothing drawn in it. */
#define A_BLOCK(ink)    (ATTR(ZX_BLACK, ink) | BRIGHT)

/* The border, and what it turns while the program is in a device call. */
#define BORDER_IDLE     ZX_WHITE
#define BORDER_BUSY     ZX_BLUE

/* ------------------------------------------------------------------ */
/* blit.asm and screen.c                                               */
/* ------------------------------------------------------------------ */

/*
 * blit.asm's one entry point reads its arguments from here rather than
 * from the stack, which keeps it out of the compiler's calling convention
 * altogether: blt_len cells from (blt_row, blt_col), glyphs from blt_text
 * until its NUL and spaces after, each cell given blt_attr.
 */
extern unsigned char        blt_row;
extern unsigned char        blt_col;
extern unsigned char        blt_len;
extern unsigned char        blt_attr;
extern unsigned char        blt_bold;
extern unsigned char        blt_rule;
extern const char          *blt_text;
extern unsigned char        zx_font[96 * 8];     /* at 7D00h: blit.asm */

void blt_run(void);

void scr_clear(unsigned char attr);
void scr_rows_clear(unsigned char first, unsigned char last, unsigned int style);

/* Write text into [col, col+width), space padded and cut to fit, in style. */
void scr_field(unsigned char row, unsigned char col, const char *text,
               unsigned char width, unsigned int style);
void scr_text(unsigned char row, unsigned char col, const char *text,
              unsigned int style);
void scr_right(unsigned char row, unsigned char rcol, const char *text,
               unsigned int style);
void scr_center(unsigned char row, const char *text, unsigned int style);

/* Repaint attributes without touching the bitmap under them. */
void scr_attr(unsigned char row, unsigned char col, unsigned char width,
              unsigned char attr);

/* Text twice the font's height, or twice its height and width ("Gmail"). */
void scr_tall(unsigned char row, unsigned char col, const char *text,
              unsigned char wide, unsigned char attr);

/* A picture of cells: rows x cols cells of 8 bitmap bytes, then one
   attribute byte a cell, in reading order (art.c's layout). */
void scr_picture(unsigned char row, unsigned char col, unsigned char rows,
                 unsigned char cols, const unsigned char *bits,
                 const unsigned char *attrs);

/* ------------------------------------------------------------------ */
/* font.c, art.c                                                       */
/* ------------------------------------------------------------------ */

/* The ROM's font into zx_font; 0 when no 48 BASIC ROM could be found. */
unsigned char font_load(void);

#include "art.h"

/* ------------------------------------------------------------------ */
/* input.c                                                             */
/* ------------------------------------------------------------------ */

void          kbd_init(void);
unsigned char kbd_caps_lock(void);

/* ui.c: input.c's word that caps lock changed, for the form's marker. */
void          ui_caps(void);

/* ------------------------------------------------------------------ */
/* plat.c                                                              */
/* ------------------------------------------------------------------ */

/* The ROM's frame counter at 5C78h, which its interrupt counts. */
#define FRAMES_LOW      (*(volatile unsigned char *) 0x5C78)

#endif /* ZX_PLATFORM_H */
