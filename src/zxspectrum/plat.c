/*
 * Start-up, frames, the border and leaving.
 *
 * The program runs with the ROM's IM 1 interrupt left on: it counts FRAMES
 * (5C78h) fifty times a second, which is the clock between device reads and
 * what plat_vsync() waits on. While fujinet-lib has the card's window paged
 * in for a call, the card answers that interrupt instead and FRAMES stands
 * still; tick.c's resync takes care of the minutes lost.
 */

#include <arch/z80.h>
#include <intrinsic.h>

#include "../gmail.h"
#include "platform.h"

/* The card's mailbox, through window slot 2 at 2000h (fujinet-firmware's
   pico/zxspectrum/firmware/include/fuji_mailbox.h, which fujinet-lib's
   bus/zxspectrum mirrors). fujinet-lib has no call for a reset into
   CONFIG, so the card command is sent here, as the game clients do. */
#define PORT_PAGE_B     0x293B
#define PORT_CONTROL    0x2A3B
#define PAGE_MAILBOX    0x48
#define CTL_PAGED       0x01
#define CARD_MAGIC0     (*(volatile unsigned char *) 0x2409)
#define CARD_MAGIC1     (*(volatile unsigned char *) 0x240A)
#define CARD_CMDSEQ     (*(volatile unsigned char *) 0x2423)
#define CARD_REGS       ((volatile unsigned char *) 0x2500)
#define REG_CARD_ARG    0x14
#define REG_CARD_CMD    0x1C
#define REG_CARD_SEQ    0x1D
#define CARD_RESET      1
#define RESET_CONFIG    1

#define FRAMES          ((volatile unsigned char *) 0x5C78)

static void border(unsigned char colour)
{
    z80_outp(0x00FE, colour);
}

/* Page the mailbox in, unless it already is; 1 if it was. */
static unsigned char page_in(void)
{
    unsigned char was_in = (unsigned char) (z80_inp(PORT_CONTROL) & CTL_PAGED);

    z80_outp(PORT_PAGE_B, PAGE_MAILBOX);
    z80_outp(PORT_CONTROL, CTL_PAGED);
    return was_in;
}

static void page_out(unsigned char was_in)
{
    if (!was_in)
        z80_outp(PORT_CONTROL, 0);
}

/*
 * Is there a FujiNet card? Its mailbox carries 'F' 'N' at 2409h; without a
 * card that is the ROM. Asked before anything else talks to the card,
 * because a library call to a card that isn't there waits out its whole
 * timeout -- a minute and a half -- before it says so.
 */
static unsigned char card_present(void)
{
    unsigned char was_in, found;

    intrinsic_di();
    was_in = page_in();
    found = (unsigned char) (CARD_MAGIC0 == 'F' && CARD_MAGIC1 == 'N');
    page_out(was_in);
    intrinsic_ei();
    return found;
}

/* The card resets the Spectrum into CONFIG when the command's sequence
   number changes; it never comes back from that. */
static void reset_to_config(void)
{
    unsigned char want;
    unsigned int spin;

    intrinsic_di();
    page_in();
    want = (unsigned char) (CARD_CMDSEQ + 1);
    CARD_REGS[REG_CARD_ARG] = RESET_CONFIG;
    CARD_REGS[REG_CARD_CMD] = CARD_RESET;
    CARD_REGS[REG_CARD_SEQ] = want;
    for (spin = 1; spin && CARD_CMDSEQ != want; spin++)
        ;
    page_out(0);
    intrinsic_ei();
}

static void restart(void)
{
    ((void (*)(void)) 0)();
}

void plat_init(void)
{
    border(BORDER_IDLE);
    font_load();
    scr_clear(A_PAGE);
    kbd_init();

    if (!card_present()) {
        ui_notfound();
        plat_anykey();
        restart();
    }
}

void plat_shutdown(void)
{
    reset_to_config();
    restart();
}

void plat_net_begin(void)
{
    border(BORDER_BUSY);
}

void plat_net_end(void)
{
    border(BORDER_IDLE);
}

void plat_vsync(void)
{
    intrinsic_ei();
    intrinsic_halt();
}

/* FRAMES is three bytes the interrupt may be carrying between: read until
   two readings agree. */
unsigned long plat_ticks(void)
{
    unsigned long first, again;

    do {
        first = FRAMES[0] | ((unsigned int) FRAMES[1] << 8)
              | ((unsigned long) FRAMES[2] << 16);
        again = FRAMES[0] | ((unsigned int) FRAMES[1] << 8)
              | ((unsigned long) FRAMES[2] << 16);
    } while (first != again);
    return first;
}

unsigned char plat_fps(void)
{
    return 50;
}
