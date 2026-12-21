/*
 * The text layer over blit.asm: fields, right and centre alignment, the
 * attribute-only repaint, tall text and pictures.
 *
 * Every call that draws glyphs also sets their attributes, so what a cell
 * looks like never depends on what was there before.
 */

#include <string.h>

#include "../gmail.h"
#include "platform.h"

#define BITMAP      ((unsigned char *) 0x4000)
#define ATTRS       ((unsigned char *) 0x5800)

/* The top bitmap line of cell (row, col); the cell's next line is 256 on. */
static unsigned char *cell_line(unsigned char row, unsigned char col)
{
    return (unsigned char *) (0x4000u
        | ((unsigned int) (row & 0x18) << 8)
        | ((unsigned int) (row & 7) << 5)
        | col);
}

static unsigned char *cell_attr(unsigned char row, unsigned char col)
{
    return ATTRS + ((unsigned int) row << 5) + col;
}

void scr_clear(unsigned char attr)
{
    memset(BITMAP, 0, 6144);
    memset(ATTRS, attr, 768);
}

void scr_field(unsigned char row, unsigned char col, const char *text,
               unsigned char width, unsigned int style)
{
    if (col >= SCR_COLS)
        return;
    if (width > SCR_COLS - col)
        width = (unsigned char) (SCR_COLS - col);

    blt_row  = row;
    blt_col  = col;
    blt_len  = width;
    blt_attr = (unsigned char) style;
    blt_bold = (unsigned char) ((style & STY_BOLD) ? 1 : 0);
    blt_rule = (unsigned char) ((style & STY_RULE) ? 1 : 0);
    blt_text = text;
    blt_run();
}

void scr_rows_clear(unsigned char first, unsigned char last, unsigned int style)
{
    unsigned char row;

    for (row = first; row <= last; row++)
        scr_field(row, 0, "", SCR_COLS, style);
}

void scr_text(unsigned char row, unsigned char col, const char *text,
              unsigned int style)
{
    size_t len = strlen(text);

    scr_field(row, col, text, (unsigned char) (len > SCR_COLS ? SCR_COLS : len),
              style);
}

/* Ending at column rcol. Text wider than the room to its left keeps its
   start and loses its end, as a field does. */
void scr_right(unsigned char row, unsigned char rcol, const char *text,
               unsigned int style)
{
    size_t len = strlen(text);

    if (len > (size_t) rcol + 1)
        len = (size_t) rcol + 1;
    scr_field(row, (unsigned char) (rcol + 1 - len), text, (unsigned char) len,
              style);
}

void scr_center(unsigned char row, const char *text, unsigned int style)
{
    size_t len = strlen(text);

    if (len > SCR_COLS)
        len = SCR_COLS;
    scr_field(row, (unsigned char) ((SCR_COLS - len) / 2), text,
              (unsigned char) len, style);
}

void scr_attr(unsigned char row, unsigned char col, unsigned char width,
              unsigned char attr)
{
    if (col >= SCR_COLS)
        return;
    if (width > SCR_COLS - col)
        width = (unsigned char) (SCR_COLS - col);
    memset(cell_attr(row, col), attr, width);
}

/* Each nibble's four pixels doubled across a byte, for wide text. */
static const unsigned char wide_bits[16] = {
    0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F,
    0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF
};

/*
 * Bold text two rows tall, and two columns wide as well when `wide`: each of
 * the glyph's lines is drawn twice. The app bar's "Gmail", the flat screens'
 * larger one and the form's title, none of which is drawn often enough to be
 * worth the assembler.
 */
void scr_tall(unsigned char row, unsigned char col, const char *text,
              unsigned char wide, unsigned char attr)
{
    const unsigned char *glyph;
    unsigned char *line;
    unsigned char chr, src, pix, half, step, cells;

    cells = (unsigned char) (wide ? 2 : 1);
    for (; *text && col + cells <= SCR_COLS; text++, col += cells) {
        chr = (unsigned char) *text;
        if (chr < 0x20 || chr > 0x7F)
            chr = '?';
        glyph = zx_font + ((unsigned int) (chr - 0x20) << 3);

        for (half = 0; half < 2; half++) {
            line = cell_line((unsigned char) (row + half), col);
            for (step = 0; step < 8; step++) {
                src = glyph[(half << 2) + (step >> 1)];
                pix = (unsigned char) (src | (src >> 1));
                if (wide) {
                    line[0] = wide_bits[pix >> 4];
                    line[1] = wide_bits[pix & 15];
                } else {
                    line[0] = pix;
                }
                line += 256;
            }
            memset(cell_attr((unsigned char) (row + half), col), attr, cells);
        }
    }
}

void scr_picture(unsigned char row, unsigned char col, unsigned char rows,
                 unsigned char cols, const unsigned char *bits,
                 const unsigned char *attrs)
{
    unsigned char *line;
    unsigned char rdx, cdx, step;

    for (rdx = 0; rdx < rows; rdx++) {
        for (cdx = 0; cdx < cols; cdx++) {
            line = cell_line((unsigned char) (row + rdx),
                             (unsigned char) (col + cdx));
            for (step = 0; step < 8; step++) {
                *line = *bits++;
                line += 256;
            }
        }
        memcpy(cell_attr((unsigned char) (row + rdx), col), attrs, cols);
        attrs += cols;
    }
}
