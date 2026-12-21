/*
 * Screen painters: the inbox, the reader, the compose form and the flat
 * screens (splash, busy, errors, sent).
 *
 * Thirty-two columns by twenty-four rows. Every screen keeps its last two
 * rows for key hints -- each key in a reverse-video cap, its meaning beside
 * it -- because the Spectrum has nowhere else to say what the keys do. That
 * leaves the inbox the portable sixteen entries, under a two-row app bar and
 * a rule row, with a three-row panel spelling out the selection below.
 *
 * Colour does what weight and shade do in Gmail. An unread message is bold
 * on BRIGHT white, a read one plain on the normal white that reads as grey,
 * the selection is cyan, and each sender has an initial on a colour of its
 * own, as in Gmail's phone app. The thin rules are a pixel row along the top
 * of a row of cells, which the ROM font never draws in.
 */

#include <stdlib.h>
#include <string.h>

#include "../gmail.h"
#include "platform.h"

/* ------------------------------------------------------------------ */
/* Geometry                                                            */
/* ------------------------------------------------------------------ */

#define RIGHT_COL       (SCR_COLS - 1)
#define HINT_ROW        22                      /* rows 22-23 */

/* App bar: the mark at columns 0-3, "Gmail" two rows tall beside it. */
#define WORD_COL        (LOGO_SMALL_COLS + 1)

/* Inbox. */
#define RULE_ROW        2
#define LIST_TOP        3                       /* rows 3..18 */
#define PANEL_ROW       19                      /* rows 19-21 */
#define COL_AVATAR      0
#define COL_LINE        1                       /* the row's colour runs 1..31 */
#define W_FROM          11                      /* columns 2-12 */
#define W_SUBJ          18                      /* columns 14-31 */
#define W_DATE          (ENT_DATE_LEN - 1)
#define W_PAGE          (SCR_COLS - W_DATE - 1)

#if LIST_TOP + IDX_MAX > PANEL_ROW
#error "IDX_MAX no longer fits between the rule and the panel"
#endif

/* Reader. */
#define MSG_NAME_COL    2
#define MSG_NAME_W      17                      /* columns 2-18, a gap, the date */
#define MSG_SUBJ_ROW    1                       /* rows 1-2 */
#define MSG_RULE_ROW    3
#define MSG_TOP         4                       /* rows 4..21 */

#if MSG_TOP + MSG_ROWS > HINT_ROW
#error "MSG_ROWS no longer fits above the hint rows"
#endif

/* Flat screens. */
#define FLAT_LOGO_ROW   3
#define FLAT_LOGO_COL   ((SCR_COLS - LOGO_LARGE_COLS) / 2)
#define FLAT_WORD_ROW   9                       /* rows 9-10 */
#define FLAT_WORD_COL   11                      /* five letters, two wide */
#define FLAT_HEAD       13
#define FLAT_BODY       15
#define PROGRESS_MSG    17
#define PROGRESS_BAR    19
#define PROGRESS_W      24
#define FLAT_CODES      20

/* Form. */
#define FRM_TO_ROW      2
#define FRM_SUBJ_ROW    3
#define FRM_RULE_ROW    4
#define FRM_BODY_TOP    5                       /* rows 5..18 */
#define FRM_HINT        (FRM_BODY_TOP + FRM_VBODY)
#define FRM_MSG_ROW     (FRM_HINT + 1)
#define FRM_HDR_COL     5
#define FRM_HDR_W       (SCR_COLS - FRM_HDR_COL)

#if FRM_MSG_ROW >= HINT_ROW
#error "the form no longer fits above the hint rows -- lower FRM_VBODY"
#endif

static char sbuf[40];
static char nbuf[12];
static char line[SCR_COLS + 1];
static char detbuf[ENT_NAME_LEN + ENT_SUBJ_LEN + 4];
static char wrapped[2][SCR_COLS + 1];
static char datebuf[ENT_DATE_LEN];

/* The screen that is up, so the reader can repaint only its body on a
   scroll and the hint rows are drawn only when they change. */
#define SCREEN_OTHER    0
#define SCREEN_READER   1
static unsigned char screen_up;

/* ------------------------------------------------------------------ */
/* Key hints                                                           */
/* ------------------------------------------------------------------ */

/* A set is two rows, each ended by a { 0 } entry -- an empty row too. */
struct hint {
    const char   *cap;          /* 0: the end of a row */
    const char   *label;
    unsigned char attr;
};

static const struct hint inbox_hints[] = {
    { "ENTER", "Read", A_CAP }, { "6/7", "Move", A_CAP }, { "5/8", "Page", A_CAP },
    { 0, 0, 0 },
    { "C", "Compose", A_CAP_NEW }, { "R", "Refresh", A_CAP }, { "Q", "Quit", A_CAP },
    { 0, 0, 0 }
};

static const struct hint reader_hints[] = {
    { "R", "Reply", A_CAP }, { "F", "Forward", A_CAP }, { "ENTER", "Back", A_CAP },
    { 0, 0, 0 },
    { "6/7", "Line", A_CAP }, { "5/8", "Page", A_CAP },
    { 0, 0, 0 }
};

static const struct hint form_hints[] = {
    { "SYM+ENTER", "Send", A_CAP_SEND }, { "BREAK", "Close", A_CAP },
    { 0, 0, 0 },
    { "CAPS+5-8", "Move", A_CAP }, { "DELETE", "", A_CAP }, { "CAPS+2", "Caps", A_CAP },
    { 0, 0, 0 }
};

static const struct hint key_hints[] = {
    { "ANY KEY", "Continue", A_CAP },
    { 0, 0, 0 },
    { 0, 0, 0 }                 /* an empty second row */
};

static const struct hint *hints_up;

/* Where the form's "Caps" label is, for ui_caps(). */
static unsigned char caps_col;

/* Two rows of caps and labels under a rule, the second row's end the last
   cell on the screen. A set already on screen is left alone. */
static void draw_hints(const struct hint *set)
{
    unsigned char row = HINT_ROW;
    unsigned char col = 0;
    unsigned char len;

    if (set == hints_up)
        return;
    hints_up = set;

    scr_field(HINT_ROW, 0, "", SCR_COLS, A_PAGE | STY_RULE);
    scr_field(HINT_ROW + 1, 0, "", SCR_COLS, A_PAGE);

    for (; row <= HINT_ROW + 1; set++) {
        if (!set->cap) {
            row++;
            col = 0;
            continue;
        }
        /* No rule through a cap: its black top row carries the line. */
        len = (unsigned char) strlen(set->cap);
        scr_field(row, col, set->cap, len, set->attr);
        col = (unsigned char) (col + len + 1);
        if (set->label[0]) {
            if (!strcmp(set->label, "Caps"))
                caps_col = col;
            len = (unsigned char) strlen(set->label);
            scr_field(row, col, set->label, len,
                      A_PAGE | (row == HINT_ROW ? STY_RULE : 0));
            col = (unsigned char) (col + len + 1);
        }
    }
}

/* A fresh screen: everything white, nothing remembered. */
static void fresh(void)
{
    scr_clear(A_PAGE);
    hints_up = 0;
    screen_up = SCREEN_OTHER;
}

/* ------------------------------------------------------------------ */
/* The clock                                                           */
/* ------------------------------------------------------------------ */

/*
 * Where the wall clock goes on the screen that is up, or CLK_NONE: the app
 * bar's second row on the inbox and the form, the rule row in the reader,
 * nowhere on the flat screens (they are up while the program is inside a
 * device call, when the clock is stopped anyway).
 */
#define CLK_NONE    0xFF
static unsigned char clk_row = CLK_NONE;
static unsigned char clk_col;
static unsigned int  clk_style;
static char          clkbuf[6];

void ui_clock(void)
{
    if (clk_row == CLK_NONE || !gm_clock_ok)
        return;

    clkbuf[0] = (char) ('0' + gm_h / 10);
    clkbuf[1] = (char) ('0' + gm_h % 10);
    clkbuf[2] = ':';
    clkbuf[3] = (char) ('0' + gm_mi / 10);
    clkbuf[4] = (char) ('0' + gm_mi % 10);
    clkbuf[5] = '\0';

    scr_right(clk_row, clk_col, clkbuf, clk_style);
}

/* ------------------------------------------------------------------ */
/* Senders                                                             */
/* ------------------------------------------------------------------ */

/* Gmail's phone app gives each sender an initial on a colour of its own. */
static const unsigned char avatar_attrs[6] = {
    ATTR(ZX_WHITE, ZX_BLUE) | BRIGHT,
    ATTR(ZX_WHITE, ZX_RED) | BRIGHT,
    ATTR(ZX_WHITE, ZX_MAGENTA) | BRIGHT,
    ATTR(ZX_BLACK, ZX_GREEN) | BRIGHT,
    ATTR(ZX_BLACK, ZX_CYAN) | BRIGHT,
    ATTR(ZX_BLACK, ZX_YELLOW) | BRIGHT
};

/* The sender's initial, bold, on the colour its name hashes to. */
static void draw_avatar(unsigned char row, const char *name)
{
    unsigned char sum = 0;
    char initial[2];
    const char *scan;

    initial[0] = '?';
    initial[1] = '\0';
    for (scan = name; *scan; scan++) {
        if (initial[0] == '?'
            && ((*scan >= 'A' && *scan <= 'Z') || (*scan >= 'a' && *scan <= 'z')
                || (*scan >= '0' && *scan <= '9')))
            initial[0] = (char) ((*scan >= 'a' && *scan <= 'z') ? *scan - 0x20 : *scan);
        sum = (unsigned char) (sum * 3 + (unsigned char) *scan);
    }
    scr_field(row, COL_AVATAR, initial, 1, avatar_attrs[sum % 6] | STY_BOLD);
}

/* ------------------------------------------------------------------ */
/* Flat screens                                                        */
/* ------------------------------------------------------------------ */

static void flat_screen(void)
{
    clk_row = CLK_NONE;
    fresh();
    scr_picture(FLAT_LOGO_ROW, FLAT_LOGO_COL, LOGO_LARGE_ROWS, LOGO_LARGE_COLS,
                logo_large_bits, logo_large_attrs);
    scr_tall(FLAT_WORD_ROW, FLAT_WORD_COL, "Gmail", 1, A_PAGE);
}

void ui_splash(void)
{
    flat_screen();
    scr_center(FLAT_HEAD, "Waiting for FujiNet", A_META);
}

void ui_notfound(void)
{
    flat_screen();
    scr_center(FLAT_HEAD, "FujiNet not found", A_ALERT | STY_BOLD);
    scr_center(FLAT_BODY, "Check the FujiNet card", A_PAGE);
    draw_hints(key_hints);
}

void ui_busy(unsigned char reason)
{
    flat_screen();

    if (reason == BUSY_INDEX) {
        scr_center(FLAT_HEAD, "Opening mailbox...", A_PAGE | STY_BOLD);
        scr_center(FLAT_BODY, "Up to 60 seconds", A_META);
    } else if (reason == BUSY_SEND) {
        scr_center(FLAT_HEAD, "Sending message...", A_PAGE | STY_BOLD);
    } else {
        scr_center(FLAT_HEAD, "Fetching message...", A_PAGE | STY_BOLD);
    }
}

#ifdef GM_PROGRESS_UI
void ui_auth_phase(void)
{
    scr_field(PROGRESS_MSG, 0, "", SCR_COLS, A_PAGE);
    scr_center(PROGRESS_MSG, "Authorizing...", A_PAGE);
}

/* Google's own loading bar: the four colours in turn, on a grey track. */
static const unsigned char bar_inks[4] = {
    ZX_BLUE, ZX_RED, ZX_YELLOW, ZX_GREEN
};

void ui_fetch_progress(unsigned char current, unsigned char total)
{
    unsigned char fill, cell, col;

    if (total == 0)
        return;

    strcpy(sbuf, "Loading ");
    utoa(current, nbuf, 10);
    strcat(sbuf, nbuf);
    strcat(sbuf, " of ");
    utoa(total, nbuf, 10);
    strcat(sbuf, nbuf);
    scr_field(PROGRESS_MSG, 0, "", SCR_COLS, A_PAGE);
    scr_center(PROGRESS_MSG, sbuf, A_PAGE);

    fill = (unsigned char) ((unsigned int) current * PROGRESS_W / total);
    if (fill > PROGRESS_W)
        fill = PROGRESS_W;

    col = (SCR_COLS - PROGRESS_W) / 2;
    for (cell = 0; cell < PROGRESS_W; cell++)
        scr_field(PROGRESS_BAR, (unsigned char) (col + cell), "", 1,
                  (cell < fill) ? A_BLOCK(bar_inks[(cell >> 1) & 3]) : A_READ);
}
#endif

void ui_sent(void)
{
    flat_screen();
    scr_center(FLAT_HEAD, "Message sent", A_PAGE | STY_BOLD);
    draw_hints(key_hints);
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
        strcpy(sbuf, "Error ");
        utoa(code, sbuf + 6, 10);
        first = sbuf;
        break;
    }

    flat_screen();
    scr_center(FLAT_HEAD, "Gmail error", A_ALERT | STY_BOLD);
    scr_center(FLAT_BODY, first, A_PAGE);
    if (second)
        scr_center((unsigned char) (FLAT_BODY + 1), second, A_PAGE);

    /* The raw codes under the friendly text: the difference between a
       reportable bug and "it just says error". Built after the default
       branch has finished with sbuf. */
    strcpy(sbuf, gm_stage);
    strcat(sbuf, " code ");
    utoa(code, nbuf, 10);
    strcat(sbuf, nbuf);
    strcat(sbuf, " dev ");
    utoa(gm_dev_ecode, nbuf, 10);
    strcat(sbuf, nbuf);
    scr_center(FLAT_CODES, sbuf, A_META);

    draw_hints(key_hints);
}

/* ------------------------------------------------------------------ */
/* Inbox                                                               */
/* ------------------------------------------------------------------ */

static void app_bar(void)
{
    scr_picture(0, 0, LOGO_SMALL_ROWS, LOGO_SMALL_COLS,
                logo_small_bits, logo_small_attrs);
    scr_tall(0, WORD_COL, "Gmail", 0, A_PAGE);
}

/*
 * "1-16/137", flush right on the rule row, stepping down to the position
 * alone and then the size alone when the mailbox outgrows the room beside
 * the date.
 */
static void page_indicator(void)
{
    if (gm_count == 0) {
        sbuf[0] = '\0';
        return;
    }

    ultoa(gm_range + 1, sbuf, 10);
    strcat(sbuf, "-");
    ultoa(gm_range + gm_count, nbuf, 10);
    strcat(sbuf, nbuf);
    strcat(sbuf, "/");
    ultoa(gm_total, nbuf, 10);
    strcat(sbuf, nbuf);
    if (strlen(sbuf) <= W_PAGE)
        return;

    ultoa(gm_range + 1, sbuf, 10);
    strcat(sbuf, "/");
    ultoa(gm_total, nbuf, 10);
    strcat(sbuf, nbuf);
    if (strlen(sbuf) <= W_PAGE)
        return;

    ultoa(gm_total, sbuf, 10);
}

/* The rule row: the selected message's date, then the page indicator. */
static void draw_rule(void)
{
    scr_field(RULE_ROW, 0, "", SCR_COLS, A_PAGE | STY_RULE);

    if (gm_count) {
        date_fmt(datebuf, gm_index[gm_sel].ts);
        scr_field(RULE_ROW, 0, datebuf, W_DATE, A_META | STY_RULE);
    }

    page_indicator();
    scr_right(RULE_ROW, RIGHT_COL, sbuf, A_META | STY_RULE);
}

/* One list row: the avatar, then From and Subject in one run of the row's
   colour from column 1 to the edge. */
static void draw_entry(unsigned char slot)
{
    struct entry *ent = &gm_index[slot];
    unsigned char row = (unsigned char) (LIST_TOP + slot);
    unsigned int  style;
    size_t        len;

    style = (slot == gm_sel) ? A_SEL : (ent->unread ? A_PAGE : A_READ);
    if (ent->unread)
        style |= STY_BOLD;

    memset(line, ' ', SCR_COLS);
    line[SCR_COLS] = '\0';
    len = strlen(ent->name);
    memcpy(line + 1, ent->name, len > W_FROM ? W_FROM : len);
    len = strlen(ent->subject);
    memcpy(line + 2 + W_FROM, ent->subject, len > W_SUBJ ? W_SUBJ : len);

    draw_avatar(row, ent->name);
    scr_field(row, COL_LINE, line, SCR_COLS - COL_LINE, style);
}

/* The three rows under the list: the sender whole, then the subject over two
   rows, broken on a word. */
static void draw_panel(void)
{
    unsigned int  rows;
    unsigned char idx;

    if (gm_count == 0) {
        scr_field(PANEL_ROW, 0, "", SCR_COLS, A_PAGE | STY_RULE);
        scr_rows_clear(PANEL_ROW + 1, PANEL_ROW + 2, A_PAGE);
        return;
    }

    scr_field(PANEL_ROW, 0, gm_index[gm_sel].name, SCR_COLS,
              A_PAGE | STY_BOLD | STY_RULE);

    strcpy(detbuf, gm_index[gm_sel].subject);
    rows = wrap_text(detbuf, (char *) wrapped, 2, SCR_COLS, SCR_COLS + 1);
    for (idx = 0; idx < 2; idx++)
        scr_field((unsigned char) (PANEL_ROW + 1 + idx), 0,
                  (idx < rows) ? (const char *) wrapped[idx] : "", SCR_COLS, A_PAGE);
}

void ui_inbox(void)
{
    unsigned char idx;

    fresh();
    app_bar();
    scr_right(0, RIGHT_COL, "Inbox", A_ALERT | STY_BOLD);

    clk_row = 1;
    clk_col = RIGHT_COL;
    clk_style = A_META;
    ui_clock();

    draw_rule();

    if (gm_count == 0)
        scr_center(LIST_TOP + 7, "No messages", A_META);
    else
        for (idx = 0; idx < gm_count; idx++)
            draw_entry(idx);

    draw_panel();
    draw_hints(inbox_hints);
}

void ui_inbox_sel(unsigned char from, unsigned char dest)
{
    if (from < gm_count)
        draw_entry(from);
    if (dest < gm_count)
        draw_entry(dest);

    draw_rule();
    draw_panel();
}

/* ------------------------------------------------------------------ */
/* Message reader                                                      */
/* ------------------------------------------------------------------ */

/*
 * Repainted on every scroll, so the header -- sender, date, subject -- is
 * drawn only when the reader comes up, and the body rows are written in
 * place with no clear first: every one of them is written either way, and a
 * clear would show as a flash.
 */
void ui_message(unsigned int top)
{
    unsigned int  pages;
    unsigned int  row;
    unsigned int  nsub;
    unsigned char idx;

    if (screen_up != SCREEN_READER) {
        screen_up = SCREEN_READER;

        draw_avatar(0, gm_index[gm_sel].name);
        scr_field(0, 1, "", 1, A_PAGE);
        scr_field(0, MSG_NAME_COL, gm_index[gm_sel].name, MSG_NAME_W,
                  A_PAGE | STY_BOLD);
        date_fmt(datebuf, gm_index[gm_sel].ts);
        scr_right(0, RIGHT_COL, datebuf, A_META);

        nsub = wrap_text(gm_index[gm_sel].subject, (char *) wrapped, 2,
                         SCR_COLS, SCR_COLS + 1);
        scr_field(MSG_SUBJ_ROW, 0, wrapped[0], SCR_COLS, A_PAGE | STY_BOLD);
        scr_field(MSG_SUBJ_ROW + 1, 0, (nsub > 1) ? (const char *) wrapped[1] : "",
                  SCR_COLS, A_PAGE | STY_BOLD);
    }

    if (gm_body_rows == 0) {
        scr_field(MSG_TOP, 0, "(no text content)", SCR_COLS, A_META);
        scr_rows_clear(MSG_TOP + 1, MSG_TOP + MSG_ROWS - 1, A_PAGE);
    } else {
        for (idx = 0; idx < MSG_ROWS; idx++) {
            row = top + idx;
            scr_field((unsigned char) (MSG_TOP + idx), 0,
                      (row < gm_body_rows) ? body_row(row) : "", SCR_COLS, A_PAGE);
        }
    }

    scr_field(MSG_RULE_ROW, 0, "", SCR_COLS, A_PAGE | STY_RULE);

    pages = (gm_body_rows + MSG_ROWS - 1) / MSG_ROWS;
    if (pages == 0)
        pages = 1;

    /* The last page sits flush against the end of the body, so its offset
       falls between pages; it still counts as the last page, or the bottom
       of a message reads "15/16" and looks as if there were more. */
    if (gm_body_rows > MSG_ROWS && top >= gm_body_rows - MSG_ROWS)
        utoa(pages, sbuf, 10);
    else
        utoa((unsigned int) (top / MSG_ROWS + 1), sbuf, 10);
    strcat(sbuf, "/");
    utoa(pages, nbuf, 10);
    strcat(sbuf, nbuf);
    if (gm_body_trunc)
        strcat(sbuf, "+");
    scr_right(MSG_RULE_ROW, RIGHT_COL, sbuf, A_META | STY_RULE);

    /* Left of the page indicator, whose widest is "999/999+". */
    clk_row = MSG_RULE_ROW;
    clk_col = (unsigned char) (RIGHT_COL - 9);
    clk_style = A_META | STY_RULE;
    ui_clock();

    draw_hints(reader_hints);
}

/* ------------------------------------------------------------------ */
/* Compose form                                                        */
/* ------------------------------------------------------------------ */

/*
 * Gmail's compose window: a dark title bar, To and Subject, then the body.
 * The field being typed in is cyan, and its cursor cell FLASHes, as the
 * Spectrum's own editor cursor does.
 */

static unsigned char frm_row(unsigned char fld)
{
    if (fld == F_TO)
        return FRM_TO_ROW;
    if (fld == F_SUBJ)
        return FRM_SUBJ_ROW;
    return (unsigned char) (FRM_BODY_TOP + (fld - F_BODY0));
}

static unsigned char frm_col(unsigned char fld)
{
    return (unsigned char) ((fld >= F_BODY0) ? 0 : FRM_HDR_COL);
}

unsigned char ui_form_width(unsigned char fld)
{
    return (unsigned char) ((fld >= F_BODY0) ? SCR_COLS : FRM_HDR_W);
}

void ui_form(unsigned char mode)
{
    fresh();

    scr_rows_clear(0, 1, A_TITLE);
    scr_tall(0, 1, (mode == FRM_REPLY) ? "Reply"
                 : (mode == FRM_FWD)   ? "Forward"
                                       : "New message", 0, A_TITLE);

    clk_row = 1;
    clk_col = RIGHT_COL;
    clk_style = A_TITLE;
    ui_clock();

    scr_text(FRM_TO_ROW, 0, "To", A_META);
    scr_text(FRM_SUBJ_ROW, 0, "Subj", A_META);
    scr_field(FRM_RULE_ROW, 0, "", SCR_COLS, A_PAGE | STY_RULE);

    if (mode == FRM_REPLY)
        scr_text(FRM_HINT, 0, "Blank To/Subj = reply defaults", A_META);

    draw_hints(form_hints);
    ui_caps();
}

void ui_form_row(unsigned char fld, const char *win, unsigned char curx,
                 unsigned char active)
{
    unsigned char row = frm_row(fld);
    unsigned char col = frm_col(fld);

    scr_field(row, col, win, ui_form_width(fld), active ? A_SEL : A_PAGE);

    if (active)
        scr_attr(row, (unsigned char) (col + curx), 1, A_SEL | FLASH);
}

void ui_form_msg(unsigned char msg)
{
    const char *text;

    scr_field(FRM_MSG_ROW, 0, "", SCR_COLS, A_PAGE);

    switch (msg) {
    case FM_ASK:      text = "Send? (Y/N)";        break;
    case FM_NEEDTO:   text = "To is required";     break;
    case FM_NEEDBODY: text = "A body is required"; break;
    default:          return;                     /* FM_NONE: cleared above */
    }

    scr_field(FRM_MSG_ROW, 0, text, SCR_COLS, A_ALERT | STY_BOLD);
}

/* The hint row's "Caps" lit while caps lock is on. */
void ui_caps(void)
{
    if (hints_up != form_hints)
        return;
    scr_field(HINT_ROW + 1, caps_col, "Caps", 4,
              kbd_caps_lock() ? (A_ALERT | STY_BOLD) : A_PAGE);
}
