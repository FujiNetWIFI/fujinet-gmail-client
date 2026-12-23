/*
 * input.c -- the keyboard: the matrix (kb.s) turned into keys, a few kept
 * in hand, and the three waits gmail.h asks for.
 *
 * The program reads the matrix itself rather than through cc65's kbhit():
 * the ROM's routine (which kbhit copies) gives RUB OUT and SHIFT-O the same
 * code, $5F, and a mail client needs both a delete and '_'.
 *
 * The C1P's own way with its keys, which the desktop's typing follows:
 *
 *   SHIFT LOCK down (where it rests): letters in capitals.
 *   SHIFT LOCK up: letters in lower case, and in capitals with a SHIFT.
 *   The second sign on a key (! " # ... on the digits, @ on 0, + on ;,
 *   [ \ ] ^ _ on K L M N O) comes with the right SHIFT always, and with
 *   the left SHIFT when it is not making a capital: on any key but a
 *   letter, and on K-O with SHIFT LOCK down. (The ROM's own routine gives
 *   these, and osiemu's typing, which the desktop's paste follows.)
 *   CTRL with a letter is that control code; CTRL with RETURN sends.
 *
 * kb_service runs every 8 ms (plat.c's osi_poll), which is how often the
 * matrix is read: a key is taken when it has read down twice, and once it
 * is held REPEAT_DELAY it comes again every REPEAT_RATE.
 */

#include <stdint.h>

#include "../gmail.h"
#include "platform.h"

#define REPEAT_DELAY    450     /* ms */
#define REPEAT_RATE     80

#define MOD_LOCK    0x01        /* row 0's columns */
#define MOD_RSHIFT  0x02
#define MOD_LSHIFT  0x04
#define MOD_ESC     0x20
#define MOD_CTRL    0x40

/* Each key's sign, a row of eight columns at a time (row 0's are the
   modifiers and ESC, apart) */
static const char key_base[64] = {
    0,    0,    0,    0,    0,    0,    0,    0,
    0,    'P',  ';',  '/',  ' ',  'Z',  'A',  'Q',
    0,    ',',  'M',  'N',  'B',  'V',  'C',  'X',
    0,    'K',  'J',  'H',  'G',  'F',  'D',  'S',
    0,    'I',  'U',  'Y',  'T',  'R',  'E',  'W',
    0,    0,    0,    '\r', '\n', 'O',  'L',  '.',
    0,    0,    0x7F, '-',  ':',  '0',  '9',  '8',
    0,    '7',  '6',  '5',  '4',  '3',  '2',  '1'
};

static const char key_shift[64] = {
    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    '+',  '?',  0,    0,    0,    0,
    0,    '<',  ']',  '^',  0,    0,    0,    0,
    0,    '[',  0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    '_',  '\\', '>',
    0,    0,    0,    '=',  '*',  '@',  ')',  '(',
    0,    '\'', '&',  '%',  '$',  '#',  '"',  '!'
};

#define QUEUE   8

static uint8_t  queue[QUEUE];
static uint8_t  q_head, q_tail;
static uint8_t  seen[8];        /* kb_rows at the last look */
static uint8_t  held;           /* the key repeating (its code), or 0 */
static uint8_t  held_row, held_bit;
static uint16_t held_at;        /* osi_ms when it next comes again */
static uint16_t serviced;       /* osi_ms at the last look */

#define GAP_MS      40          /* longer between looks: the program was busy */

static void put(uint8_t key)
{
    uint8_t next = (uint8_t) ((q_tail + 1) & (QUEUE - 1));

    if (next == q_head)
        return;                 /* full: the newest is dropped */
    queue[q_tail] = key;
    q_tail = next;
}

/* The key at row, column, with row 0's modifiers as they are now */
static uint8_t sign(uint8_t idx)
{
    uint8_t mods = kb_rows[0];
    uint8_t base = (uint8_t) key_base[idx];
    uint8_t alt = (uint8_t) key_shift[idx];
    uint8_t shift = (uint8_t) (mods & (MOD_RSHIFT | MOD_LSHIFT));

    if (!base)
        return 0;
    if (base >= 'A' && base <= 'Z') {
        if (mods & MOD_CTRL)
            return (uint8_t) (base & 0x1F);
        if (alt && ((mods & MOD_RSHIFT) || (shift && (mods & MOD_LOCK))))
            return alt;
        if ((mods & MOD_LOCK) || shift)
            return base;
        return (uint8_t) (base | 0x20);
    }
    if (base == '\r' && (mods & MOD_CTRL))
        return KEY_SEND;
    if (alt && shift)
        return alt;
    return base;
}

void kb_service(void)
{
    uint8_t row, bit, col, now, fresh, key;

    /* After a while unscanned (an overlay coming in, a long draw), a key
       still held starts its delay again: the time it was held unseen is
       not holding it */
    if ((uint16_t) (osi_ms - serviced) > GAP_MS)
        held_at = osi_ms + REPEAT_DELAY;
    serviced = osi_ms;

    if (kb_scan()) {
        /* ESC is row 0's one key */
        now = kb_rows[0];
        if ((now & MOD_ESC) && !(seen[0] & MOD_ESC)) {
            put(0x1B);
            held = 0;
        }
        seen[0] = now;

        for (row = 1; row < 8; ++row) {
            now = kb_rows[row];
            fresh = (uint8_t) (now & ~seen[row]);
            seen[row] = now;
            for (col = 0, bit = 1; fresh; ++col, bit <<= 1) {
                if (!(fresh & bit))
                    continue;
                fresh &= (uint8_t) ~bit;
                key = sign((uint8_t) (row * 8 + col));
                if (!key)
                    continue;
                put(key);
                held = (key == '\r' || key == KEY_SEND) ? 0 : key;
                held_row = row;
                held_bit = bit;
                held_at = osi_ms + REPEAT_DELAY;
            }
        }
    }

    if (held) {
        if (!(kb_rows[held_row] & held_bit))
            held = 0;
        else if ((int16_t) (osi_ms - held_at) >= 0) {
            held_at += REPEAT_RATE;
            if (q_head == q_tail)       /* (no run-away when busy) */
                put(held);
        }
    }
}

/* A key in hand, or 0 */
uint8_t kb_key(void)
{
    uint8_t key;

    osi_poll();
    if (q_head == q_tail)
        return 0;
    key = queue[q_head];
    q_head = (uint8_t) ((q_head + 1) & (QUEUE - 1));
    return key;
}

/* The next key, the clock going meanwhile */
static uint8_t wait_key(void)
{
    uint8_t key;

    for (;;) {
        key = kb_key();
        if (key)
            return key;
        plat_vsync();
        clock_pump();
        ui_cursor_blink();
    }
}

unsigned char plat_getkey(void)
{
    uint8_t key;

    for (;;) {
        key = wait_key();
        if (key >= 'a' && key <= 'z')
            key -= 0x20;
        switch (key) {
        case 'U':                   return K_UP;
        case 'D': case '\n':        return K_DOWN;
        case ',': case '<':         return K_LEFT;
        case '.': case '>': case ' ': return K_RIGHT;
        case '\r':                  return K_ENTER;
        case 0x1B:                  return ui_on_inbox() ? K_QUIT : K_BACK;
        case 'R':                   return K_REPLY;
        case 'C':                   return K_COMPOSE;
        case 'F':                   return K_FORWARD;
        case 'Q':                   return K_QUIT;
        }
    }
}

void plat_anykey(void)
{
    wait_key();
}

/* The form's read: printable ASCII as typed, everything with a meaning as
   an E_* code. The moves are WordStar's: CTRL with E X S D. */
unsigned char plat_getch(void)
{
    uint8_t key;

    for (;;) {
        key = wait_key();
        switch (key) {
        case '\r':      return E_ENTER;
        case '\n':      return E_DOWN;
        case 0x05:      return E_UP;            /* CTRL-E */
        case 0x18:      return E_DOWN;          /* CTRL-X */
        case 0x13:      return E_LEFT;          /* CTRL-S */
        case 0x04:      return E_RIGHT;         /* CTRL-D */
        case 0x7F:      return E_BS;
        case 0x1B:      return E_DONE;
        case KEY_SEND:  return E_SAVE;
        }
        if (key >= 0x20 && key < 0x7F)
            return key;
    }
}
