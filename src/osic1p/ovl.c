/*
 * ovl.c -- the overlays: OVL_LIST (the inbox's and the reader's painters,
 * the fetching and the wrapping) and OVL_FORM (the compose form and the
 * send), read off the program's disk into one window at the top of memory
 * (gmail.cfg) when one is wanted and the other is in. The floppy is the
 * 610's, drive A (track.s); tools/osi/mkdisk.py puts each overlay on whole
 * tracks after the program, a sector of 7 pages a track, and writes where
 * into disk_at below ("MOVL", then its first track and its pages, for
 * each) (M.U.L.E.'s src/osic1p/bank.c).
 *
 * The doors: the portable code calls gm_fetch_index, gm_fetch_body,
 * hwm_* and compose_* by those names, which are these; the overlays' own
 * are built as ovl_* (tools/osi/build.mk). An overlay's variables are in
 * the window after it, and start at 0 each time it comes in.
 */

#include <string.h>

#include "../gmail.h"
#include "platform.h"

#define SECTOR_PAGES 7          /* (tools/osi/mkdisk.py: a track a turn) */
#define TRIES 4

extern uint8_t _OVL1_START__[];
extern uint8_t _OV1BSS_RUN__[], _OV1BSS_SIZE__[];
extern uint8_t _OV2BSS_RUN__[], _OV2BSS_SIZE__[];

/* track.s */
extern uint8_t *trk_dest;
#pragma zpsym("trk_dest")
extern uint8_t trk_skip, trk_pages, trk_now, trk_bcd;
uint8_t trk_read(uint8_t track);
void    trk_home(void);
void    trk_off(void);

/* "MOVL", each overlay's first track and pages, then the track the boot
   left the head on (the program's last) */
#pragma data-name (push, "OVLTAB")
static uint8_t disk_at[4 + 2 * 2 + 1] = { 'M', 'O', 'V', 'L' };
#pragma data-name (pop)
#define HEAD_AT     disk_at[8]

static uint8_t current;
static uint8_t homed;         /* the head's place is known */

/* Overlay ovl's tracks into the window: 0 when it all came */
static uint8_t read_in(uint8_t ovl)
{
    uint8_t  track = disk_at[2 + 2 * ovl], left = disk_at[3 + 2 * ovl], tries = 0;
    uint8_t *dest = _OVL1_START__;

    if (!track)
        return 1;
    if (!homed) {
        trk_now = HEAD_AT;      /* where the boot left the head (checked:
                                   a wrong guess reads another track's
                                   header, and the head goes home) */
        homed = 1;
    }
    while (left) {
        trk_dest = dest;
        trk_skip = 0;
        trk_pages = left > SECTOR_PAGES ? SECTOR_PAGES : left;
        trk_bcd = (uint8_t) ((track / 10) << 4 | track % 10);
        if (trk_read(track)) {
            if (++tries == TRIES)
                break;
            trk_home();
            continue;
        }
        dest += trk_pages * 256;
        left -= trk_pages;
        ++track;
        tries = 0;
        osi_poll();             /* (between tracks: the keys too) */
    }
    trk_off();
    osi_poll();
    return left;
}

#ifdef GM_TIMING
extern uint16_t tm_seen;
uint16_t tm_ovl;                /* the last load's ms */
#endif

void ovl_load(uint8_t ovl)
{
#ifdef GM_TIMING
    uint16_t start;
#endif

    if (ovl == current)
        return;
#ifdef GM_TIMING
    osi_poll();
    start = osi_ms;
#endif
    current = 0;                /* (half read, it is neither) */
    while (read_in(ovl))
        scr_center(0, "DISK ERROR: RETRYING", COL(R_ALERT));
    if (ovl == OVL_LIST)
        memset(_OV1BSS_RUN__, 0, (uint16_t) _OV1BSS_SIZE__);
    else
        memset(_OV2BSS_RUN__, 0, (uint16_t) _OV2BSS_SIZE__);
    current = ovl;
#ifdef GM_TIMING
    osi_poll();
    tm_ovl = osi_ms - start;
    tm_seen = osi_ms;
#endif
}

/* ------------------------------------------------------------------ */
/* The doors                                                           */
/* ------------------------------------------------------------------ */

unsigned char ovl_fetch_index(unsigned long range);
unsigned char ovl_fetch_body(const char *msgnum);
void          ovl_compose_new(void);
void          ovl_compose_reply(void);
void          ovl_compose_forward(void);
void          ovl_hwm_load(void);
void          ovl_hwm_flags(void);
void          ovl_hwm_update(const uint8_t *stamp);

void hwm_load(void)
{
    ovl_load(OVL_LIST);
    ovl_hwm_load();
}

void hwm_flags(void)
{
    ovl_load(OVL_LIST);
    ovl_hwm_flags();
}

void hwm_update(const uint8_t *stamp)
{
    ovl_load(OVL_LIST);
    ovl_hwm_update(stamp);
}

unsigned char gm_fetch_index(unsigned long range)
{
    ovl_load(OVL_LIST);
    ui_dated = 0;
    return ovl_fetch_index(range);
}

#ifdef GM_TIMING
uint16_t tm_body;               /* the last body's fetch and wrap, ms */
#endif

unsigned char gm_fetch_body(const char *msgnum)
{
#ifdef GM_TIMING
    unsigned char fetched;
    uint16_t      start;

    ovl_load(OVL_LIST);
    osi_poll();
    start = osi_ms;
    fetched = ovl_fetch_body(msgnum);
    osi_poll();
    tm_body = osi_ms - start;
    return fetched;
#else
    ovl_load(OVL_LIST);
    return ovl_fetch_body(msgnum);
#endif
}

void compose_new(void)
{
    ovl_load(OVL_FORM);
    ovl_compose_new();
}

void compose_reply(void)
{
    ovl_load(OVL_FORM);
    ovl_compose_reply();
}

void compose_forward(void)
{
    ovl_load(OVL_FORM);
    ovl_compose_forward();
}
