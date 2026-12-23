/*
 * ui.c -- the screens that stay in memory: the flat ones (the splash,
 * busy, errors, sent, the progress bar), the hints, the clock, the form's
 * cursor; and the doors into the overlays' painters (ovl.c reads one in,
 * then its painter runs).
 *
 * The look: Gmail on the web, a white page, when the 630 board's colour
 * is on (GM_LOOK 0; GM_LOOK 1 is the dark page). Unread mail is black,
 * read mail grey, the selection a light blue band, each sender an initial
 * on a colour of its own, as in Gmail's phone app. The 630 has no
 * coloured text on white: a cell is one colour at two levels, so the
 * selection and the avatars are bands and tiles of colour with the text in
 * their dim shade. Without colour the screen is white on black: a dot
 * marks unread mail and an arrow the selection.
 */

#include <stdlib.h>
#include <string.h>

#include "../gmail.h"
#include "platform.h"

#ifndef GM_LOOK
#define GM_LOOK     0
#endif

#if GM_LOOK == 1
/* The dark page */
const uint8_t ui_look[R_COUNT] = {
    C_PLAIN,                    /* page */
    C_PLAIN,                    /* read */
    C_CYAN | C_INVERT,          /* selection */
    C_PLAIN,                    /* meta */
    C_RED,                      /* alert */
    C_WHITE,                    /* title */
    C_PLAIN | C_INVERT,         /* cap */
    C_CYAN | C_INVERT,          /* field */
    C_PLAIN,                    /* rule */
    C_WHITE                     /* bar */
};
#else
/* The white page */
const uint8_t ui_look[R_COUNT] = {
    C_PLAIN | C_INVERT,         /* page: black on white */
    C_WHITE | C_INVERT,         /* read: grey on white */
    C_CYAN | C_INVERT,          /* selection */
    C_WHITE | C_INVERT,         /* meta */
    C_RED | C_INVERT,           /* alert */
    C_PLAIN,                    /* title: white on black */
    C_PLAIN,                    /* cap */
    C_CYAN | C_INVERT,          /* field */
    C_WHITE | C_INVERT,         /* rule: grey */
    C_WHITE                     /* bar: grey */
};
#endif

/* Blue, red, yellow, green: a lit cell in each */
const uint8_t ui_google[4] = { C_BLUE, C_RED, C_YELLOW, C_GREEN };

uint8_t  ui_screen;
char     ui_num[12];
char     ui_buf[SCR_COLS + 1];
struct ui_seen ui_seen[IDX_MAX];
uint16_t ui_dated;
char     ui_date[ENT_DATE_LEN];

/* ------------------------------------------------------------------ */
/* Geometry                                                            */
/* ------------------------------------------------------------------ */

#define LAST_COL    (SCR_COLS - 1)

#if OSI_LAYOUT == 48
#define FLAT_LOGO   0
#define FLAT_WORD   4
#define FLAT_HEAD   6
#define FLAT_BODY   7
#define PROG_MSG    8
#define PROG_BAR    9
#define FLAT_CODES  10
#define PROG_W      32
#else
#define FLAT_LOGO   1
#define FLAT_WORD   8
#define FLAT_HEAD   11
#define FLAT_BODY   13
#define PROG_MSG    16
#define PROG_BAR    18
#define FLAT_CODES  20
#define PROG_W      20
#endif

/* ------------------------------------------------------------------ */
/* Screens                                                             */
/* ------------------------------------------------------------------ */

uint8_t ui_on_inbox(void)
{
    return ui_screen == SCREEN_INBOX;
}

static uint8_t clk_row = 0xFF, clk_col, clk_color;
static char    clkbuf[6];

void ui_screen_is(uint8_t screen)
{
    ui_cursor_off();
    ui_screen = screen;
    clk_row = 0xFF;
}

void ui_fresh(uint8_t screen)
{
    ui_screen_is(screen);
    scr_clear(COL(R_PAGE));
}

/* A hint row: "\001CAP\001 label ..." -- between two \001s a key's name,
   drawn as a cap; the rest the page's */
static void hint_row(uint8_t row, const char *text)
{
    uint8_t col = 0, len, cap = 0;
    const char *end;

    scr_fill(row, 0, SCR_COLS, G_SPACE, COL(R_PAGE));
    while (*text && col < SCR_COLS) {
        if (*text == 1) {
            cap = (uint8_t) !cap;
            ++text;
            continue;
        }
        for (end = text; *end && *end != 1; ++end)
            ;
        len = (uint8_t) (end - text);
        if (len > sizeof ui_buf - 1)
            len = sizeof ui_buf - 1;
        memcpy(ui_buf, text, len);
        ui_buf[len] = '\0';
        scr_field(row, col, ui_buf, len, COL(cap ? R_CAP : R_PAGE));
        col += len;
        text = end;
    }
}

void ui_hints(const char *const *rows, uint8_t count)
{
    uint8_t idx;

    for (idx = 0; idx < count; ++idx)
        hint_row((uint8_t) (SCR_ROWS - count + idx), rows[idx]);
}

/* ------------------------------------------------------------------ */
/* The clock                                                           */
/* ------------------------------------------------------------------ */

void ui_clock_at(uint8_t row, uint8_t rcol, uint8_t color)
{
    clk_row = row;
    clk_col = rcol;
    clk_color = color;
    ui_clock();
}

void ui_clock(void)
{
    if (clk_row == 0xFF || !gm_clock_ok)
        return;

    clkbuf[0] = (char) ('0' + gm_h / 10);
    clkbuf[1] = (char) ('0' + gm_h % 10);
    clkbuf[2] = ':';
    clkbuf[3] = (char) ('0' + gm_mi / 10);
    clkbuf[4] = (char) ('0' + gm_mi % 10);
    clkbuf[5] = '\0';
    scr_right(clk_row, clk_col, clkbuf, clk_color);
}

/* ------------------------------------------------------------------ */
/* Pictures                                                            */
/* ------------------------------------------------------------------ */

void art_draw(const struct art *pic, uint8_t row, uint8_t col)
{
    uint8_t down, across, at;

    for (down = 0, at = 0; down < pic->rows; ++down)
        for (across = 0; across < pic->cols; ++across, ++at)
            scr_fill((uint8_t) (row + down), (uint8_t) (col + across), 1,
                     osi_color ? pic->glyphs[at] : pic->mono[at],
                     pic->colors[at] == ART_PAGE ? COL(R_PAGE) : pic->colors[at]);
}

/* ------------------------------------------------------------------ */
/* What the inbox shows of each message                                */
/* ------------------------------------------------------------------ */

/* The sender's initial, and the colour its name hashes to */
static void avatar_of(struct ui_seen *seen, const char *name)
{
    uint8_t sum = 0;
    const char *scan;

    seen->initial[0] = '?';
    seen->initial[1] = '\0';
    for (scan = name; *scan; ++scan) {
        if (seen->initial[0] == '?'
            && ((*scan >= 'A' && *scan <= 'Z') || (*scan >= 'a' && *scan <= 'z')
                || (*scan >= '0' && *scan <= '9')))
            seen->initial[0] = (char) ((*scan >= 'a' && *scan <= 'z') ? *scan - 0x20 : *scan);
        sum = (uint8_t) (sum * 3 + (uint8_t) *scan);
    }
    seen->hue = (uint8_t) (sum % 5);
}

/* A message's date and avatar, worked out once a fetch: while the fetch's
   progress bar is up (ui_fetch_progress, as each message comes in), or
   else when the inbox first draws it (ui_list.c) */
void ui_seen_fill(unsigned char slot)
{
    struct entry   *ent = &gm_index[slot];
    struct ui_seen *seen = &ui_seen[slot];

    if (ui_dated & (1u << slot))
        return;
    date_fmt(ui_date, ent->ts);
    seen->date[0] = ' ';                /* (the gap before it) */
    memcpy(seen->date + 1, ui_date, DATE_SHORT);
    seen->date[DATE_SHORT + 1] = '\0';
    avatar_of(seen, ent->name);
    ui_dated |= 1u << slot;
}

/* ------------------------------------------------------------------ */
/* The form's cursor                                                   */
/* ------------------------------------------------------------------ */

static uint8_t *cur_cell;       /* 0: none */
static uint8_t  cur_glyph, cur_color, cur_lit;
static uint16_t cur_at;

#define BLINK_MS    400

/* Lit: the cell inverted (colour), or a block (none) */
static void cur_show(uint8_t lit)
{
    cur_lit = lit;
    if (osi_color)
        cur_cell[0x400] = (uint8_t) (lit ? cur_color ^ C_INVERT : cur_color);
    else
        *cur_cell = lit ? G_BLOCK : cur_glyph;
}

void ui_cursor(uint8_t row, uint8_t col)
{
    ui_cursor_off();
    cur_cell = scr_cell(row, col);
    cur_glyph = *cur_cell;
    cur_color = (uint8_t) (cur_cell[0x400] & 0x0F);
    cur_show(1);
    cur_at = osi_ms;
}

/* The cell as it was -- unless the row under it has been drawn again
   since, which leaves it as it should be */
void ui_cursor_off(void)
{
    if (cur_cell && cur_lit
        && (osi_color ? (uint8_t) (cur_cell[0x400] & 0x0F) == (cur_color ^ C_INVERT)
                      : *cur_cell == G_BLOCK))
        cur_show(0);
    cur_cell = 0;
}

void ui_cursor_blink(void)
{
    if (!cur_cell || (uint16_t) (osi_ms - cur_at) < BLINK_MS)
        return;
    cur_at = osi_ms;
    cur_show((uint8_t) !cur_lit);
}

/* ------------------------------------------------------------------ */
/* Flat screens                                                        */
/* ------------------------------------------------------------------ */

static const char *const key_hints[] = {
    "\001ANY KEY\001 Continue"
};

static void flat_screen(void)
{
    ui_fresh(SCREEN_OTHER);
    art_draw(&art_logo, FLAT_LOGO, (uint8_t) ((SCR_COLS - art_logo.cols) / 2));
    scr_center(FLAT_WORD, "Gmail", COL(R_META));
}

void ui_splash(void)
{
    flat_screen();
    scr_center(FLAT_HEAD, "Waiting for FujiNet", COL(R_META));
}

void ui_notfound(void)
{
    flat_screen();
    scr_center(FLAT_HEAD, "FujiNet not found", COL(R_ALERT));
    scr_center(FLAT_BODY, "Check the FujiNet card", COL(R_PAGE));
    ui_hints(key_hints, 1);
}

void ui_busy(unsigned char reason)
{
    flat_screen();

    if (reason == BUSY_INDEX) {
        scr_center(FLAT_HEAD, "Opening mailbox...", COL(R_PAGE));
        scr_center(FLAT_BODY, "Up to 60 seconds", COL(R_META));
    } else if (reason == BUSY_SEND)
        scr_center(FLAT_HEAD, "Sending message...", COL(R_PAGE));
    else
        scr_center(FLAT_HEAD, "Fetching message...", COL(R_PAGE));
}

#ifdef GM_PROGRESS_UI
void ui_auth_phase(void)
{
    scr_fill(PROG_MSG, 0, SCR_COLS, G_SPACE, COL(R_PAGE));
    scr_center(PROG_MSG, "Authorizing...", COL(R_PAGE));
}

/* Google's own loading bar: its four colours in turn, on a grey track */
void ui_fetch_progress(unsigned char current, unsigned char total)
{
    uint8_t fill, cell, col;

    if (total == 0)
        return;

    strcpy(ui_buf, "Loading ");
    utoa(current, ui_num, 10);
    strcat(ui_buf, ui_num);
    strcat(ui_buf, " of ");
    utoa(total, ui_num, 10);
    strcat(ui_buf, ui_num);
    scr_fill(PROG_MSG, 0, SCR_COLS, G_SPACE, COL(R_PAGE));
    scr_center(PROG_MSG, ui_buf, COL(R_PAGE));

    /* The message just in: its date and avatar now, while the bar is up,
       rather than at the inbox's first paint */
    ui_seen_fill((unsigned char) (current - 1));

    fill = (uint8_t) ((unsigned int) current * PROG_W / total);
    if (fill > PROG_W)
        fill = PROG_W;

    col = (SCR_COLS - PROG_W) / 2;
    for (cell = 0; cell < PROG_W; ++cell)
        if (cell < fill)
            scr_fill(PROG_BAR, (uint8_t) (col + cell), 1, G_BLOCK,
                     ui_google[(cell >> 1) & 3]);
        else
            scr_fill(PROG_BAR, (uint8_t) (col + cell), 1,
                     osi_color ? G_SPACE : G_HALF_LOW, COL(R_BAR));
}
#endif

void ui_sent(void)
{
    flat_screen();
    scr_center(FLAT_HEAD, "Message sent", COL(R_PAGE));
    ui_hints(key_hints, 1);
}

void ui_error(unsigned char code)
{
    const char *first;
    const char *second = 0;

    switch (code) {
    case GM_NOAUTH:
        first = "Authorize Google in";
        second = "the FujiNet Web UI";
        break;
    case GM_DENIED:
        first = "Google access denied";
        second = "Re-authorize (scope)";
        break;
    case GM_NOTFOUND:
        first = "Message not found";
        second = "Refresh the inbox";
        break;
    case GM_REJECTED:
        first = "Draft rejected";
        second = "Check the address";
        break;
    case GM_TOOBIG:
        first = "Message too large";
        break;
    case GM_NOSERVICE:
        first = "Service unavailable";
        second = "Check the connection";
        break;
    case 0:
        first = "No reply from";
        second = "the FujiNet (timeout)";
        break;
    default:
        strcpy(ui_buf, "Error ");
        utoa(code, ui_buf + 6, 10);
        first = ui_buf;
        break;
    }

    flat_screen();
    scr_center(FLAT_HEAD, "Gmail error", COL(R_ALERT));
    scr_center(FLAT_BODY, first, COL(R_PAGE));
    if (second)
        scr_center((uint8_t) (FLAT_BODY + 1), second, COL(R_PAGE));

    /* The raw codes under the friendly text (after the default branch is
       done with ui_buf) */
    strcpy(ui_buf, gm_stage);
    strcat(ui_buf, " code ");
    utoa(code, ui_num, 10);
    strcat(ui_buf, ui_num);
    strcat(ui_buf, " dev ");
    utoa(gm_dev_ecode, ui_num, 10);
    strcat(ui_buf, ui_num);
    scr_center(FLAT_CODES, ui_buf, COL(R_META));

    ui_hints(key_hints, 1);
}

/* ------------------------------------------------------------------ */
/* The overlays' painters                                              */
/* ------------------------------------------------------------------ */

#ifdef GM_TIMING
/* For the rig: the last paint of each, ms (the overlay's load apart) */
uint16_t tm_inbox, tm_sel, tm_msg;
static uint16_t tm_start;
#define TM_START()  (osi_poll(), tm_start = osi_ms)
#define TM_END(dest) (osi_poll(), (dest) = osi_ms - tm_start)
#else
#define TM_START()
#define TM_END(dest)
#endif

void ui_inbox(void)
{
    ovl_load(OVL_LIST);
    TM_START();
    list_inbox();
    TM_END(tm_inbox);
}

void ui_inbox_sel(unsigned char from, unsigned char dest)
{
    ovl_load(OVL_LIST);
    TM_START();
    list_inbox_sel(from, dest);
    TM_END(tm_sel);
}

void ui_message(unsigned int top)
{
    ovl_load(OVL_LIST);
    TM_START();
    list_message(top);
    TM_END(tm_msg);
}
