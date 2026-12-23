/*
 * ui_list.c -- the inbox and the reader (an overlay: OVL_LIST, with the
 * fetching and the wrapping that only they need; ui.c's ui_inbox,
 * ui_inbox_sel and ui_message read it in and call these).
 *
 * 24 x 24: the app bar, "Inbox" and where the page is, then ten messages
 * two rows each -- the sender and the date, then the subject, as Gmail's
 * phone app lists them -- and two rows of keys. The reader: the sender,
 * the subject on two rows, a rule with the date and the page, 18 rows of
 * the message, the keys.
 *
 * 48 x 12: the app bar with "Inbox" and the page, ten messages a row each
 * (sender, subject, date), a row of keys. The reader: the sender and the
 * date, the subject and the page, 9 rows of the message, the keys.
 *
 * Nothing here keeps a value between calls: the overlay is read in again
 * after the form has had the window.
 */

#include <stdlib.h>
#include <string.h>

#include "../gmail.h"
#include "platform.h"

#define LAST_COL    (SCR_COLS - 1)

#if OSI_LAYOUT == 48
#define LIST_TOP    1
#define ENTRY_ROWS  1
#define W_NAME      16              /* columns 2-17, a gap */
#define W_SUBJ      22              /* columns 19-40, then the date */
#define HINT_ROWS   1
#define MSG_TOP     2
#define W_PAGE      10
static const char *const inbox_hints[] = {
    "\001RET\001 Read \001U/D\001 Move \001<>\001 Pg \001C\001 New \001R\001 Refresh \001ESC\001 Quit"
};
static const char *const reader_hints[] = {
    "\001R\001 Reply \001F\001 Forward \001U/D\001 Line \001<>\001 Page \001ESC\001 Back"
};
#else
#define LIST_TOP    2
#define ENTRY_ROWS  2
#define W_NAME      15              /* columns 2-16, then a gap, the date */
#define W_SUBJ      22              /* columns 2-23, the second row */
#define HINT_ROWS   2
#define MSG_TOP     4
#define W_PAGE      10
static const char *const inbox_hints[] = {
    "\001RET\001 Read \001U/D\001 Move \001<>\001 Pg",
    "\001C\001 New \001R\001 Refresh \001ESC\001 Quit"
};
static const char *const reader_hints[] = {
    "\001R\001 Reply \001F\001 Fwd \001ESC\001 Back",
    "\001U/D\001 Line \001<>\001 Page"
};
#endif

#if LIST_TOP + IDX_MAX * ENTRY_ROWS > SCR_ROWS - HINT_ROWS
#error "IDX_MAX no longer fits between the app bar and the keys"
#endif
#if MSG_TOP + MSG_ROWS > SCR_ROWS - HINT_ROWS
#error "MSG_ROWS no longer fits above the keys"
#endif

/* (resident, in LOWBSS: the overlay's window is the tighter) */
#pragma bss-name (push, "LOWBSS")
#if OSI_LAYOUT != 48
static char wrapped[2][SCR_COLS + 1];
#endif
#pragma bss-name (pop)

/* ------------------------------------------------------------------ */
/* The app bar, the senders */

/* The avatars' tiles: a bright colour, the initial in its dim shade */
static const uint8_t avatar_colors[5] = {
    C_RED | C_INVERT, C_GREEN | C_INVERT, C_YELLOW | C_INVERT,
    C_CYAN | C_INVERT, C_MAGENTA | C_INVERT
};

static void appbar(void)
{
    art_draw(&art_mark, 0, 0);
    scr_text(0, (uint8_t) (art_mark.cols + 1), "Gmail", COL(R_PAGE));
}

/* ------------------------------------------------------------------ */
/* Inbox                                                               */
/* ------------------------------------------------------------------ */

/* "1-10/137", or shorter when the mailbox outgrows the room */
static void page_text(void)
{
    char *buf = ui_buf;

    buf[0] = '\0';
    if (gm_count == 0)
        return;

    ultoa(gm_range + 1, buf, 10);
    strcat(buf, "-");
    ultoa(gm_range + gm_count, ui_num, 10);
    strcat(buf, ui_num);
    strcat(buf, "/");
    ultoa(gm_total, ui_num, 10);
    strcat(buf, ui_num);
    if (strlen(buf) <= W_PAGE)
        return;

    ultoa(gm_range + 1, buf, 10);
    strcat(buf, "/");
    ultoa(gm_total, ui_num, 10);
    strcat(buf, ui_num);
    if (strlen(buf) <= W_PAGE)
        return;

    ultoa(gm_total, buf, 10);
}

static void draw_entry(unsigned char slot)
{
    struct entry *ent = &gm_index[slot];
    uint8_t row = (uint8_t) (LIST_TOP + slot * ENTRY_ROWS);
    uint8_t sel = (uint8_t) (slot == gm_sel);
    uint8_t color = COL(sel ? R_SEL : (ent->unread ? R_PAGE : R_READ));
    uint8_t mark = G_SPACE;
    struct ui_seen *seen = &ui_seen[slot];

    ui_seen_fill(slot);

    if (UI_MARKS)
        mark = sel ? G_POINTER : (ent->unread ? G_BULLET : G_SPACE);

    SCR_FIELD(row, 0, seen->initial, 1, avatar_colors[seen->hue]);
    SCR_FILL(row, 1, 1, mark, color);
    SCR_FIELD(row, 2, ent->name, W_NAME, color);
#if OSI_LAYOUT == 48
    SCR_FILL(row, 2 + W_NAME, 1, G_SPACE, color);
    SCR_FIELD(row, 3 + W_NAME, ent->subject, W_SUBJ, color);
#endif
    SCR_FIELD(row, LAST_COL - DATE_SHORT, seen->date, DATE_SHORT + 1, color);
#if OSI_LAYOUT != 48
    SCR_FILL(row + 1, 0, 2, G_SPACE, color);
    SCR_FIELD(row + 1, 2, ent->subject, W_SUBJ, color);
#endif
}

static void draw_heading(void)
{
    page_text();
#if OSI_LAYOUT == 48
    scr_text(0, 12, "Inbox", COL(R_PAGE));
    scr_right(0, LAST_COL - 6, ui_buf, COL(R_META));
#else
    scr_fill(1, 3, SCR_COLS - 3, G_SPACE, COL(R_PAGE));
    scr_text(1, 3, "Inbox", COL(R_PAGE));
    scr_right(1, LAST_COL, ui_buf, COL(R_META));
#endif
}

/* The whole inbox. Only the rows nothing else draws over are cleared
   first: each message's rows and the keys' are written whole. */
void list_inbox(void)
{
    unsigned char idx;

    ui_screen_is(SCREEN_INBOX);
    scr_rows(0, LIST_TOP - 1, COL(R_PAGE));
    if (gm_count < IDX_MAX)
        scr_rows((uint8_t) (LIST_TOP + gm_count * ENTRY_ROWS),
                 SCR_ROWS - HINT_ROWS - 1, COL(R_PAGE));
    appbar();
    ui_clock_at(0, LAST_COL, COL(R_META));
    draw_heading();

    if (gm_count == 0)
        scr_center(LIST_TOP + IDX_MAX * ENTRY_ROWS / 2 - 1, "No messages", COL(R_META));
    else
        for (idx = 0; idx < gm_count; ++idx)
            draw_entry(idx);

    ui_hints(inbox_hints, HINT_ROWS);
}

void list_inbox_sel(unsigned char from, unsigned char dest)
{
    if (from < gm_count)
        draw_entry(from);
    if (dest < gm_count)
        draw_entry(dest);
}

/* ------------------------------------------------------------------ */
/* Reader                                                              */
/* ------------------------------------------------------------------ */

static void page_of(unsigned int top)
{
    unsigned int pages = (gm_body_rows + MSG_ROWS - 1) / MSG_ROWS;

    if (pages == 0)
        pages = 1;
    /* The last page sits flush with the end, between pages: it is still
       the last */
    if (gm_body_rows > MSG_ROWS && top >= gm_body_rows - MSG_ROWS)
        utoa(pages, ui_buf, 10);
    else
        utoa(top / MSG_ROWS + 1, ui_buf, 10);
    strcat(ui_buf, "/");
    utoa(pages, ui_num, 10);
    strcat(ui_buf, ui_num);
    if (gm_body_trunc)
        strcat(ui_buf, "+");
}

static void draw_header(void)
{
    struct entry *ent = &gm_index[gm_sel];

    ui_fresh(SCREEN_READER);
    scr_field(0, 0, ui_seen[gm_sel].initial, 1, avatar_colors[ui_seen[gm_sel].hue]);
    date_fmt(ui_date, ent->ts);
#if OSI_LAYOUT == 48
    scr_field(0, 2, ent->name, 28, COL(R_PAGE));
    scr_field(0, 30, ui_date, ENT_DATE_LEN - 1, COL(R_META));
    ui_clock_at(0, LAST_COL, COL(R_META));
    scr_field(1, 0, ent->subject, SCR_COLS - W_PAGE + 3, COL(R_PAGE));
#else
    scr_field(0, 2, ent->name, 16, COL(R_PAGE));
    ui_clock_at(0, LAST_COL, COL(R_META));
    {
        unsigned int nsub = wrap_text(ent->subject, (char *) wrapped, 2,
                                      SCR_COLS, SCR_COLS + 1);
        scr_field(1, 0, wrapped[0], SCR_COLS, COL(R_PAGE));
        scr_field(2, 0, nsub > 1 ? wrapped[1] : "", SCR_COLS, COL(R_PAGE));
    }
    scr_fill(3, 0, SCR_COLS, G_RULE, COL(R_RULE));
    scr_text(3, 0, ui_date, COL(R_META));
#endif
    ui_hints(reader_hints, HINT_ROWS);
}

void list_message(unsigned int top)
{
    unsigned int  row;
    unsigned char idx;

    if (ui_screen != SCREEN_READER)
        draw_header();

    if (gm_body_rows == 0) {
        scr_field(MSG_TOP, 0, "(no text content)", SCR_COLS, COL(R_META));
        scr_rows(MSG_TOP + 1, MSG_TOP + MSG_ROWS - 1, COL(R_PAGE));
    } else
        for (idx = 0, row = top; idx < MSG_ROWS; ++idx, ++row)
            SCR_FIELD(MSG_TOP + idx, 0, row < gm_body_rows ? body_row(row) : "",
                      SCR_COLS, COL(R_PAGE));

    page_of(top);
#if OSI_LAYOUT == 48
    scr_fill(1, SCR_COLS - W_PAGE + 3, W_PAGE - 3, G_SPACE, COL(R_PAGE));
    scr_right(1, LAST_COL, ui_buf, COL(R_META));
#else
    scr_fill(3, 12, SCR_COLS - 12, G_RULE, COL(R_RULE));
    scr_right(3, LAST_COL, ui_buf, COL(R_META));
#endif
}
