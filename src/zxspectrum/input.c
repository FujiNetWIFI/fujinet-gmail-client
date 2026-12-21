/*
 * The keyboard and a Kempston joystick.
 *
 * The eight half-rows of five keys are read straight from the ULA, as
 * fujinet-config's and the game clients' Spectrum code does, rather than
 * through the ROM's KEYBOARD routine: that one types BASIC keywords.
 *
 *   CAPS SHIFT   capitals, and the Spectrum's own meanings for the digits:
 *                5-8 the arrows, 0 DELETE, 1 EDIT, 2 CAPS LOCK; with SPACE
 *                it is BREAK
 *   SYMBOL SHIFT the symbols printed in red on the keys (SYM+2 is @); with
 *                ENTER it sends a message from the form, as Ctrl+Enter does
 *                in Gmail
 *
 * Outside the form 5-8 are the arrows unshifted too, the way most Spectrum
 * programs take them.
 *
 * A key counts once two scans a frame apart agree. CAPS SHIFT and a digit
 * pressed together can reach the scan a moment apart, and the digit alone
 * must not be taken for the key. The arrows and DELETE repeat while held.
 */

#include <arch/z80.h>

#include "../gmail.h"
#include "platform.h"

/* Codes for the keys that are not ASCII. */
#define KEY_LEFT        0x80
#define KEY_DOWN        0x81
#define KEY_UP          0x82
#define KEY_RIGHT       0x83
#define KEY_DELETE      0x84
#define KEY_EDIT        0x85
#define KEY_CAPSLOCK    0x86
#define KEY_BREAK       0x87
#define KEY_SEND        0x88
#define KEY_FIRE        0x89    /* the joystick's button */
#define KEY_ENTER       0x0D

/* Held this many frames, a repeating key starts; then every REPEAT_RATE. */
#define REPEAT_DELAY    20
#define REPEAT_RATE     4

#define KEMPSTON_PORT   0x001F
#define KEMPSTON_TRIES  2000

/* Half-row by half-row (FEFEh first), bit 0 up: unshifted, then with CAPS
   SHIFT, then with SYMBOL SHIFT. 0 is a shift key, or nothing. */
static const unsigned char plain_keys[40] = {
    0,   'z', 'x', 'c', 'v',
    'a', 's', 'd', 'f', 'g',
    'q', 'w', 'e', 'r', 't',
    '1', '2', '3', '4', '5',
    '0', '9', '8', '7', '6',
    'p', 'o', 'i', 'u', 'y',
    KEY_ENTER, 'l', 'k', 'j', 'h',
    ' ', 0,   'm', 'n', 'b'
};

static const unsigned char caps_keys[40] = {
    0,   'Z', 'X', 'C', 'V',
    'A', 'S', 'D', 'F', 'G',
    'Q', 'W', 'E', 'R', 'T',
    KEY_EDIT, KEY_CAPSLOCK, 0, 0, KEY_LEFT,
    KEY_DELETE, 0, KEY_RIGHT, KEY_UP, KEY_DOWN,
    'P', 'O', 'I', 'U', 'Y',
    KEY_ENTER, 'L', 'K', 'J', 'H',
    KEY_BREAK, 0, 'M', 'N', 'B'
};

static const unsigned char symbol_keys[40] = {
    0,   ':', '`', '?', '/',
    '~', '|', '\\', '{', '}',
    '<', '>', '<', '<', '>',
    '!', '@', '#', '$', '%',
    '_', ')', '(', '\'', '&',
    '"', ';', 0,   ']', '[',
    KEY_SEND, '=', '+', '-', '^',
    ' ', 0,   '.', ',', '*'
};

static unsigned char has_kempston;
static unsigned char caps_lock;

/* The scan as it was last time, the frame it first read so, the key held
   and the frame it was taken or last repeated. */
static unsigned char scan_last;
static unsigned char scan_since;
static unsigned char key_held;
static unsigned char key_since;

#ifdef GM_FAKE_KEYS
/* Scripted keys, as the Adam takes them: the program drives itself that far
   and then waits on the real keyboard. */
static const unsigned char fake_keys[] = { GM_FAKE_KEYS };
static unsigned char fake_idx;
#endif

static unsigned char half_row(unsigned char row)
{
    return z80_inp((unsigned int) ((unsigned char) ~(1 << row)) << 8 | 0xFE);
}

/*
 * A Kempston answers with 000FUDLR. With none the bus floats -- FFh in the
 * border, screen bytes during the picture -- so a frame's worth of reads
 * with bits 5-7 always clear says there is one.
 */
void kbd_init(void)
{
    unsigned int tries;

    has_kempston = 1;
    for (tries = 0; tries < KEMPSTON_TRIES; tries++) {
        if (z80_inp(KEMPSTON_PORT) & 0xE0) {
            has_kempston = 0;
            break;
        }
    }
}

unsigned char kbd_caps_lock(void)
{
    return caps_lock;
}

/* The key down now, or 0: the last one found when several are. */
static unsigned char scan_keys(void)
{
    unsigned char key, row, bits, col, idx, caps_down, sym_down, code;

    key = 0;
    caps_down = (unsigned char) !(half_row(0) & 0x01);
    sym_down = (unsigned char) !(half_row(7) & 0x02);
    for (row = 0, idx = 0; row < 8; row++) {
        bits = half_row(row);
        for (col = 0; col < 5; col++, idx++, bits >>= 1) {
            if ((bits & 1) || !plain_keys[idx])
                continue;
            if (sym_down)
                code = symbol_keys[idx];
            else if (caps_down)
                code = caps_keys[idx];
            else
                code = plain_keys[idx];
            if (code)
                key = code;
        }
    }

    if (!key && has_kempston) {
        bits = z80_inp(KEMPSTON_PORT);
        if (!(bits & 0xE0)) {
            if (bits & 0x10)
                key = KEY_FIRE;
            else if (bits & 0x08)
                key = KEY_UP;
            else if (bits & 0x04)
                key = KEY_DOWN;
            else if (bits & 0x02)
                key = KEY_LEFT;
            else if (bits & 0x01)
                key = KEY_RIGHT;
        }
    }
    return key;
}

static unsigned char repeats(unsigned char key)
{
    return (unsigned char) ((key >= KEY_LEFT && key <= KEY_DELETE)
                         || (key >= '5' && key <= '8'));
}

/* A key newly taken, a repeat, or 0. */
static unsigned char poll_key(void)
{
    unsigned char key = scan_keys();
    unsigned char now = FRAMES_LOW;

    if (key != scan_last) {
        scan_last = key;
        scan_since = now;
        return 0;
    }
    if (!key) {
        key_held = 0;
        return 0;
    }
    if (now == scan_since)
        return 0;               /* not yet a frame old */
    if (key != key_held) {
        key_held = key;
        key_since = now;
        return key;
    }
    if (repeats(key) && (unsigned char) (now - key_since) >= REPEAT_DELAY) {
        key_since = (unsigned char) (now - REPEAT_DELAY + REPEAT_RATE);
        return key;
    }
    return 0;
}

/* The next key, waiting frame by frame and keeping the clock going. */
static unsigned char wait_key(void)
{
    unsigned char key;

    for (;;) {
        key = poll_key();
        if (key)
            return key;
        plat_vsync();
        clock_pump();
    }
}

unsigned char plat_getkey(void)
{
    unsigned char key;

#ifdef GM_FAKE_KEYS
    if (fake_idx < sizeof(fake_keys))
        return fake_keys[fake_idx++];
#endif

    for (;;) {
        key = wait_key();
        switch (key) {
        case KEY_UP:    case '7':   return K_UP;
        case KEY_DOWN:  case '6':   return K_DOWN;
        case KEY_LEFT:  case '5':   return K_LEFT;
        case KEY_RIGHT: case '8':   return K_RIGHT;
        case KEY_ENTER:
        case KEY_FIRE:              return K_ENTER;
        case KEY_BREAK:
        case KEY_EDIT:              return K_BACK;
        case 'r': case 'R':         return K_REPLY;
        case 'c': case 'C':         return K_COMPOSE;
        case 'f': case 'F':         return K_FORWARD;
        case 'q': case 'Q':         return K_QUIT;
        }
    }
}

void plat_anykey(void)
{
#ifdef GM_FAKE_KEYS
    if (fake_idx < sizeof(fake_keys)) {
        fake_idx++;
        return;
    }
#endif
    wait_key();
}

/*
 * The form's read: printable ASCII as typed, everything with a meaning as an
 * E_* code. CAPS LOCK is kept here, and the form's marker told.
 */
unsigned char plat_getch(void)
{
    unsigned char key;

#ifdef GM_FAKE_KEYS
    if (fake_idx < sizeof(fake_keys))
        return fake_keys[fake_idx++];
#endif

    for (;;) {
        key = wait_key();
        switch (key) {
        case KEY_ENTER:     return E_ENTER;
        case KEY_UP:        return E_UP;
        case KEY_DOWN:      return E_DOWN;
        case KEY_LEFT:      return E_LEFT;
        case KEY_RIGHT:     return E_RIGHT;
        case KEY_DELETE:    return E_BS;
        case KEY_BREAK:
        case KEY_EDIT:      return E_DONE;
        case KEY_SEND:      return E_SAVE;
        case KEY_CAPSLOCK:
            caps_lock = (unsigned char) !caps_lock;
            ui_caps();
            continue;
        }
        if (key >= 0x20 && key < 0x7F) {
            if (caps_lock && key >= 'a' && key <= 'z')
                key = (unsigned char) (key - 0x20);
            return key;
        }
    }
}
