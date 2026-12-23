/*
 * screen.c -- scr.s's arguments set from C: fields, centred and
 * right-aligned text, runs of one glyph, whole rows.
 */

#include <string.h>

#include "../gmail.h"
#include "platform.h"

static void put(uint8_t row, uint8_t col, const char *text, uint8_t width,
                uint8_t pad, uint8_t color)
{
    if (row >= SCR_ROWS || col >= SCR_COLS || !width)
        return;
    if (width > SCR_COLS - col)
        width = (uint8_t) (SCR_COLS - col);
    scr_row = row;
    scr_col = col;
    scr_len = width;
    scr_src = text;
    scr_pad = pad;
    scr_color = color;
    scr_put();
}

void scr_field(uint8_t row, uint8_t col, const char *text, uint8_t width,
               uint8_t color)
{
    put(row, col, text, width, G_SPACE, color);
}

void scr_text(uint8_t row, uint8_t col, const char *text, uint8_t color)
{
    put(row, col, text, (uint8_t) strlen(text), G_SPACE, color);
}

/* Ends at rcol (included) */
void scr_right(uint8_t row, uint8_t rcol, const char *text, uint8_t color)
{
    uint8_t len = (uint8_t) strlen(text);

    if (len > rcol + 1)
        len = (uint8_t) (rcol + 1);
    put(row, (uint8_t) (rcol + 1 - len), text, len, G_SPACE, color);
}

void scr_center(uint8_t row, const char *text, uint8_t color)
{
    uint8_t len = (uint8_t) strlen(text);

    if (len > SCR_COLS)
        len = SCR_COLS;
    put(row, (uint8_t) ((SCR_COLS - len) / 2), text, len, G_SPACE, color);
}

void scr_fill(uint8_t row, uint8_t col, uint8_t len, uint8_t glyph,
              uint8_t color)
{
    put(row, col, "", len, glyph, color);
}

void scr_rows(uint8_t first, uint8_t last, uint8_t color)
{
    for (; first <= last; ++first)
        put(first, 0, "", SCR_COLS, G_SPACE, color);
}

void scr_clear(uint8_t color)
{
    scr_rows(0, SCR_ROWS - 1, color);
}

uint8_t *scr_cell(uint8_t row, uint8_t col)
{
    return OSI_VRAM + VFIRST + (unsigned int) row * VSTRIDE + col;
}

/* The whole of the screen's memory, the cells a TV doesn't show too: the
   ROM's start-up left them as they were, and some sets show a few. */
void scr_init(void)
{
    memset(OSI_VRAM, ' ', 0x400);
    if (osi_color)
        memset(OSI_CRAM, COL(R_PAGE), 0x400);
}
