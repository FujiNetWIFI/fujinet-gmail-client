/*
 * ui_form.c -- the compose form's screen (an overlay: OVL_FORM, with
 * compose.c and form.c, which are the only ones to call it).
 *
 * Gmail's compose window: a dark title bar, To and Subject, a rule, then
 * the body, and the keys at the foot (a message -- "Send?" -- takes their
 * first row while it is up). The field being typed in is a band of light
 * blue, and its cursor a cell that blinks (ui.c).
 */

#include "../gmail.h"
#include "platform.h"

#define LAST_COL    (SCR_COLS - 1)

#if OSI_LAYOUT == 48
#define TO_ROW      1
#define SUBJ_ROW    2
#define BODY_TOP    3
#define HDR_COL     8
#define MSG_ROW     11
#define HINT_ROWS   1
static const char *const form_hints[] = {
    "\001^RET\001 Send \001ESC\001 Close \001^E/X/S/D\001 Move \001RUB OUT\001 Delete"
};
#define REPLY_NOTE  "Blank To and Subject: the reply's own"
#define SUBJ_LABEL  "Subject"
#else
#define TO_ROW      1
#define SUBJ_ROW    2
#define RULE_ROW    3
#define BODY_TOP    4
#define HDR_COL     5
#define MSG_ROW     22
#define HINT_ROWS   2
static const char *const form_hints[] = {
    "\001^RET\001 Send \001ESC\001 Close",
    "\001^E/X/S/D\001 Move \001RUB\001 Del"
};
#define REPLY_NOTE  "Blank To/Subj: defaults"
#define SUBJ_LABEL  "Subj"
#endif

#if BODY_TOP + FRM_VBODY > SCR_ROWS - HINT_ROWS
#error "FRM_VBODY no longer fits above the keys"
#endif

static uint8_t frm_row(uint8_t fld)
{
    if (fld == F_TO)
        return TO_ROW;
    if (fld == F_SUBJ)
        return SUBJ_ROW;
    return (uint8_t) (BODY_TOP + (fld - F_BODY0));
}

static uint8_t frm_col(uint8_t fld)
{
    return (uint8_t) (fld >= F_BODY0 ? 0 : HDR_COL);
}

unsigned char ui_form_width(unsigned char fld)
{
    return (unsigned char) (fld >= F_BODY0 ? SCR_COLS : SCR_COLS - HDR_COL);
}

void ui_form(unsigned char mode)
{
    ui_fresh(SCREEN_FORM);

    scr_fill(0, 0, SCR_COLS, G_SPACE, COL(R_TITLE));
    scr_text(0, 1, mode == FRM_REPLY ? "Reply"
                 : mode == FRM_FWD   ? "Forward"
                                     : "New message", COL(R_TITLE));
    ui_clock_at(0, LAST_COL, COL(R_TITLE));

    scr_text(TO_ROW, 0, "To", COL(R_META));
    scr_text(SUBJ_ROW, 0, SUBJ_LABEL, COL(R_META));
#ifdef RULE_ROW
    scr_fill(RULE_ROW, 0, SCR_COLS, G_RULE, COL(R_RULE));
#endif

    ui_hints(form_hints, HINT_ROWS);
    if (mode == FRM_REPLY)
        scr_field(MSG_ROW, 0, REPLY_NOTE, SCR_COLS, COL(R_META));
}

void ui_form_row(unsigned char fld, const char *win, unsigned char curx,
                 unsigned char active)
{
    uint8_t row = frm_row(fld);
    uint8_t col = frm_col(fld);

    scr_field(row, col, win, ui_form_width(fld), COL(active ? R_FIELD : R_PAGE));
    if (active)
        ui_cursor(row, (uint8_t) (col + curx));
}

void ui_form_msg(unsigned char msg)
{
    const char *text;

    switch (msg) {
    case FM_ASK:      text = "Send? (Y/N)";        break;
    case FM_NEEDTO:   text = "To is required";     break;
    case FM_NEEDBODY: text = "A body is required"; break;
    default:
        ui_hints(form_hints, HINT_ROWS);           /* FM_NONE */
        return;
    }
    scr_field(MSG_ROW, 0, text, SCR_COLS, COL(R_ALERT));
}
