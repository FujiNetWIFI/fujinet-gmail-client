/*
 * Challenger 1P backend -- the interface the files in this directory share.
 * The portable half talks to us only through ../gmail.h.
 *
 * The screen is the C1P's own: a character a cell, from the character
 * ROM's 256 (ASCII, lower case too, and graphics), and with a 630 board a
 * colour nibble a cell. Two layouts, a program each (osi.h): 24 x 24, and
 * the Series II's 48 x 12.
 *
 * The program is bigger than the C1P: the inbox's and the reader's
 * painters, with the fetching and the wrapping, are one overlay, the
 * compose form another, both read off the disk into one window at the top
 * of memory when they are wanted (ovl.c).
 */

#ifndef OSIC1P_PLATFORM_H
#define OSIC1P_PLATFORM_H

#include <stdint.h>

#include "osi.h"

/* ------------------------------------------------------------------ */
/* scr.s and screen.c                                                  */
/* ------------------------------------------------------------------ */

extern uint8_t     scr_row, scr_col, scr_len, scr_color, scr_pad;
extern const char *scr_src;
#pragma zpsym("scr_row")
#pragma zpsym("scr_col")
#pragma zpsym("scr_len")
#pragma zpsym("scr_color")
#pragma zpsym("scr_pad")
#pragma zpsym("scr_src")
void scr_put(void);

void scr_init(void);
void scr_clear(uint8_t color);
void scr_rows(uint8_t first, uint8_t last, uint8_t color);

/* Text into [col, col+width), space padded and cut to fit */
void scr_field(uint8_t row, uint8_t col, const char *text, uint8_t width,
               uint8_t color);
void scr_text(uint8_t row, uint8_t col, const char *text, uint8_t color);
void scr_right(uint8_t row, uint8_t rcol, const char *text, uint8_t color);
void scr_center(uint8_t row, const char *text, uint8_t color);
/* scr_field and scr_fill without the call: the writer's arguments set in
   place, for the paths drawn most (a cc65 call with six arguments costs
   about what the writer does to fill a row). No clipping: the caller's
   field must be on the screen. */
#define SCR_PUT(row, col, text, width, pad, color) \
    (scr_row = (row), scr_col = (col), scr_src = (text), scr_len = (width), \
     scr_pad = (pad), scr_color = (color), scr_put())
#define SCR_FIELD(row, col, text, width, color) \
    SCR_PUT(row, col, text, width, G_SPACE, color)
#define SCR_FILL(row, col, len, glyph, color) \
    SCR_PUT(row, col, "", len, glyph, color)

/* len cells of one ROM glyph */
void scr_fill(uint8_t row, uint8_t col, uint8_t len, uint8_t glyph,
              uint8_t color);
uint8_t *scr_cell(uint8_t row, uint8_t col);

/* ROM glyphs */
#define G_SPACE     0x20
#define G_BLOCK     0xA1        /* every dot */
#define G_RULE      0x84        /* a line across the middle */
#define G_RULE_TOP  0x87        /* a line along the top */
#define G_RULE_LOW  0x80        /* a line along the bottom */
#define G_BULLET    0xE8        /* a filled round dot */
#define G_POINTER   0xED        /* a fat arrow, right */
#define G_HALF_LOW  0x9A        /* the lower half lit */

/* ------------------------------------------------------------------ */
/* Colour roles (ui.c's look; all 0 without colour)                    */
/* ------------------------------------------------------------------ */

#define R_PAGE      0           /* text on the page */
#define R_READ      1           /* a read message's row */
#define R_SEL       2           /* the selection */
#define R_META      3           /* dates, counts, labels */
#define R_ALERT     4           /* an error's heading */
#define R_TITLE     5           /* the form's title bar */
#define R_CAP       6           /* a key's name in the hints */
#define R_FIELD     7           /* the field being typed in */
#define R_RULE      8
#define R_BAR       9           /* the progress bar's track */
#define R_COUNT     10

extern const uint8_t ui_look[R_COUNT];
#define COL(role)   (ui_look[role])

/* Marks for unread mail and the selection, where colour doesn't show them */
#if GM_LOOK == 1
#define UI_MARKS    1
#else
#define UI_MARKS    (!osi_color)
#endif

/* The four colours of Google's, for the bar and the mark (0 in mono) */
extern const uint8_t ui_google[4];

/* ------------------------------------------------------------------ */
/* ui.c -- the resident half of the painters                           */
/* ------------------------------------------------------------------ */

/* Which screen is up: the key waits ask (ESC quits only from the inbox) */
#define SCREEN_OTHER    0
#define SCREEN_INBOX    1
#define SCREEN_READER   2
#define SCREEN_FORM     3
extern uint8_t ui_screen;
uint8_t ui_on_inbox(void);

/* A fresh screen of the page's colour, nothing remembered; or the same
   with the screen left alone (for a painter that draws every cell) */
void ui_fresh(uint8_t screen);
void ui_screen_is(uint8_t screen);

/* The hints: a set of rows, each "CAP label CAP label ..." with the caps
   marked by a leading '\x01'; drawn on the screen's last rows. */
void ui_hints(const char *const *rows, uint8_t count);

/* Where the wall clock goes on the screen that is up */
void ui_clock_at(uint8_t row, uint8_t rcol, uint8_t color);

/* The form's cursor: a cell that blinks while a key is waited for */
void ui_cursor(uint8_t row, uint8_t col);
void ui_cursor_off(void);
void ui_cursor_blink(void);

extern char ui_num[12];
extern char ui_buf[SCR_COLS + 1];

/* What the inbox shows of each message that takes working out, done once
   for each fetch: the short date ("Aug 28": date.c's reckoning takes 50
   milliseconds for each message on the 1 MHz 6502), and the avatar's
   initial and colour. One bit for each message in ui_dated; ovl.c's fetch
   door clears them. */
#define DATE_SHORT  6
struct ui_seen {
    char    date[DATE_SHORT + 2];       /* a space, then the date */
    char    initial[2];
    uint8_t hue;
};
extern struct ui_seen ui_seen[IDX_MAX];
extern uint16_t       ui_dated;
extern char           ui_date[ENT_DATE_LEN];    /* date.c's whole date */
void ui_seen_fill(unsigned char slot);

/* ------------------------------------------------------------------ */
/* art.c (tools/osi/mklogo.py)                                         */
/* ------------------------------------------------------------------ */

/* A picture: rows x cols cells, glyphs then colours (ART_PAGE: the
   page's), and mono: the picture without colour */
#define ART_PAGE    0xFF
struct art {
    uint8_t        rows, cols;
    const uint8_t *glyphs;
    const uint8_t *colors;
    const uint8_t *mono;
};
extern const struct art art_logo;           /* the splash's */
extern const struct art art_mark;           /* the app bar's */
void art_draw(const struct art *pic, uint8_t row, uint8_t col);

/* ------------------------------------------------------------------ */
/* ovl.c -- the overlays                                               */
/* ------------------------------------------------------------------ */

#define OVL_LIST    1           /* inbox, reader, fetching, wrapping */
#define OVL_FORM    2           /* the compose form, the send */
void ovl_load(uint8_t ovl);

/* The overlays' entries, the resident stubs' targets */
void list_inbox(void);
void list_inbox_sel(unsigned char from, unsigned char dest);
void list_message(unsigned int top);

/* ------------------------------------------------------------------ */
/* kb.s and input.c                                                    */
/* ------------------------------------------------------------------ */

extern uint8_t kb_rows[8];
uint8_t kb_scan(void);
void    kb_service(void);
uint8_t kb_key(void);

#define KEY_SEND    0x1D        /* CTRL-RETURN */

#endif
