/*
 * plat.c -- the Challenger 1P's clock, its start-up and the way back to
 * CONFIG (after fujinet-weather's osic1p/src/plat.c).
 *
 * Nothing on a C1P interrupts, so every clock here is the card's TICK, an
 * 8-bit millisecond count, folded into 16 bits whenever anything looks at
 * it: osi_poll, which the key waits call all the time and the pipe's byte
 * wait (portio.c) calls every millisecond while the FujiNet works, and the
 * floppy reader (track.s) while an overlay comes in. A fold has to come
 * at least every quarter second or a lap of TICK is lost.
 *
 * gmail.h's frame clock runs on it at 50 a second, and so does the
 * keyboard: a scan every 8 ms (input.c's kb_service).
 */

#include <string.h>

#include <fujinet-fuji.h>

#include "../gmail.h"
#include "platform.h"

#define INFO_LEN    6
#define INFO_WAIT   300         /* ms for each byte of the card's INFO */
#define FRAME_MS    20          /* plat_fps() = 50 */
#define SCAN_MS     8

uint8_t  osi_color;
uint8_t  osi_prefs;
uint16_t osi_ms;
uint8_t  osi_tick_last;
uint16_t osi_ms_pending;

static unsigned long frames;
static uint8_t       frame_ms;
static uint16_t      scan_at;

/* A 630 board's colour memory keeps 4 bits; with none, nothing is there. */
static uint8_t probe_630(void)
{
    uint8_t old, low, high;

    old = OSI_CRAM[0];
    OSI_CRAM[0] = 0x05;
    low = OSI_CRAM[0] & 0x0F;
    OSI_CRAM[0] = 0x0A;
    high = OSI_CRAM[0] & 0x0F;
    OSI_CRAM[0] = old;
    return low == 0x05 && high == 0x0A;
}

/* CONFIG's screen setting, from the card's INFO ('C' '1', then four
   settings, the last the screen); 0 when no card answers. */
static uint8_t card_prefs(void)
{
    static uint8_t info[INFO_LEN];
    uint8_t  idx, last;
    uint16_t waited;

    PIPE_CONTROL = CTL_FLUSH;
    PIPE_CONTROL = CTL_INFO;
    for (idx = 0; idx < INFO_LEN; ++idx) {
        for (waited = 0; !(PIPE_STATUS & ST_AVAIL); ) {
            last = PIPE_TICK;
            while (PIPE_TICK == last && !(PIPE_STATUS & ST_AVAIL))
                ;
            if (++waited > INFO_WAIT)
                return 0;
        }
        info[idx] = PIPE_GETC;
    }
    if (info[0] != 'C' || info[1] != '1')
        return 0;
    return info[5];
}

/* LOWBSS ($0200-$0FFF, below the program: gmail.cfg) is not in the file
   and not cleared by cc65's start-up: the variables there (build.mk's
   --bss-name) start at 0 as BSS's do. */
extern uint8_t _LOWBSS_RUN__[], _LOWBSS_SIZE__[];

void osi_init(void)
{
    memset(_LOWBSS_RUN__, 0, (uint16_t) _LOWBSS_SIZE__);
    osi_prefs = card_prefs();
    osi_color = probe_630() && (osi_prefs & PREF_COLOR);
    TONE_CONTROL = 0;
    OSI_VCTRL = VCTRL_LAYOUT | (osi_color ? VCTRL_CLR : 0);
    PIPE_CONTROL = CTL_FLUSH;
    osi_tick_last = PIPE_TICK;
}

#ifdef GM_TIMING
/* For the rig (tools/osi/rig/steps/timing.steps): the longest time between
   two looks at the clock and the keys, overlay loads aside (ovl.c) */
uint16_t tm_gap, tm_seen;
#endif

void osi_poll(void)
{
    uint8_t  now = PIPE_TICK;
    uint16_t add;

    osi_ms_pending += (uint8_t) (now - osi_tick_last);
    osi_tick_last = now;
    add = osi_ms_pending;
    if (!add)
        return;
    osi_ms_pending = 0;
    osi_ms += add;
#ifdef GM_TIMING
    if ((uint16_t) (osi_ms - tm_seen) > tm_gap)
        tm_gap = osi_ms - tm_seen;
    tm_seen = osi_ms;
#endif

    /* the frames: the remainder carries */
    while (add >= FRAME_MS) {
        add -= FRAME_MS;
        ++frames;
    }
    frame_ms += (uint8_t) add;
    if (frame_ms >= FRAME_MS) {
        frame_ms -= FRAME_MS;
        ++frames;
    }

    if ((uint16_t) (osi_ms - scan_at) >= SCAN_MS) {
        scan_at = osi_ms;
        kb_service();
    }
}

/* Back to CONFIG: the card boots it at the ROM's next D (fw #2839; before
   it a track-cache card boots this disk again). The ROM's reset, $FF00,
   starts over at its D/C/W/M prompt. */
void osi_config(void)
{
    fuji_set_boot_mode(FUJI_BOOT_MODE_CONFIG);
    OSI_VCTRL = 0;
    memset(OSI_VRAM, ' ', 0x400);
    __asm__("jmp $FF00");
}

/* ------------------------------------------------------------------ */
/* gmail.h's platform calls                                            */
/* ------------------------------------------------------------------ */

void stack_low(void);

void plat_init(void)
{
    stack_low();
#ifdef GM_TIMING
    /* For the rig: the C stack's page ($0F00-$0FDF, under what this call
       is using) marked, to see how deep it ever goes */
    memset((void *) 0x0F00, 0xA5, 0x00E0);
#endif
    osi_init();
    scr_init();
#ifdef GM_SHOW_FLAT
    /* For the rig's pictures (tools/osi/rig/steps/flat.steps): each flat
       screen in turn, a key apiece */
    gm_stage = "open";
    ui_splash();
    plat_anykey();
    ui_busy(BUSY_INDEX);
    ui_auth_phase();
    plat_anykey();
    ui_fetch_progress(4, 10);
    plat_anykey();
    ui_busy(BUSY_BODY);
    plat_anykey();
    ui_notfound();
    plat_anykey();
    ui_error(GM_NOAUTH);
    plat_anykey();
    ui_busy(BUSY_SEND);
    plat_anykey();
    ui_sent();
    plat_anykey();
#endif
}

void plat_shutdown(void)
{
    osi_config();
}

/* The pipe and the floppy are the one card's: nothing to stop. */
void plat_net_begin(void)
{
}

void plat_net_end(void)
{
}

void plat_vsync(void)
{
    unsigned long start = frames;

    do
        osi_poll();
    while (frames == start);
}

unsigned long plat_ticks(void)
{
    osi_poll();
    return frames;
}

unsigned char plat_fps(void)
{
    return 1000 / FRAME_MS;
}
