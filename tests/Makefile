# Host-side tests for the portable text handling.
#
# src/wrap.c, src/sanitize.c, src/body.c, src/date.c and src/form.c depend on
# nothing but the C library, so they build natively. Everything else in src/
# needs cc65 and a FujiNet, and is exercised through the emulator instead --
# src/clock.c is nothing but a device call, so hosttest.c owns the two
# variables it would otherwise define, and net.c is the transport, so
# hosttest.c owns the index record, the selection, and the draft channel
# (gm_send_put becomes the capture the form tests assert against).
#
# Built once per screen shape, because the core's fixed widths are overridable
# and the backends do override them. hosttest is the Atari's shape, hosttest80
# the Apple II's and hosttest32 the CoCo's, which is the only way the
# width-dependent wrap and split paths get covered at widths the Atari never
# reaches in either direction.
#
# hosttestadam is the fourth, and it is not a duplicate of the CoCo's. Both are
# 32 columns, but the CoCo pays for its narrow screen by dropping IDX_MAX to 11;
# the Adam has five more rows and keeps the portable 16. So this is the only
# shape where the widest index meets the narrowest wrap, and the only one whose
# row budget is 320.
#
# hosttestdos and hosttestdos40 are one backend, not two: MS-DOS ships a single
# binary that stores 78-column rows and picks its wrap width at boot from the
# video mode. hosttestdos is that binary on an 80-column screen; hosttestdos40
# is the same storage wrapping to 38, which is the only shape anywhere with
# WRAP_COLS narrower than BODY_COLS and therefore the only one that covers the
# GM_RT_COLS hook at all.
#
# What none of them can catch is a code generator getting the arithmetic wrong.
# The CoCo's off-by-two day of the month -- see the note on mp in src/date.c --
# passed every assertion here and was found by capturing the running screen,
# because the fault was in CMOC's 8-bit multiply and not in this source at all.

CC      ?= cc
CFLAGS  ?= -O1 -g -Wall -Wextra -Wno-unused-parameter

# Keep in step with CFLAGS_EXTRA_APPLE2ENH in the top-level Makefile.
CFLAGS80 = -DBODY_COLS=78 -DBODY_ROWS=176 -DLINE_CAP=256 -DENT_SUBJ_LEN=128
CFLAGS80 += -DFRM_NBODY=42 -DFRM_VBODY=14 -DFRM_BODY_COLS=76

# Keep in step with CFLAGS_EXTRA_COCO. LINE_CAP is absent from both, on purpose:
# the CoCo keeps the 200-byte default.
CFLAGS32 = -DBODY_COLS=32 -DBODY_ROWS=142 -DENT_SUBJ_LEN=48 -DIDX_MAX=11
CFLAGS32 += -DFRM_NBODY=24 -DFRM_VBODY=6 -DFRM_BODY_COLS=32

# Keep in step with CFLAGS_EXTRA_ADAM. IDX_MAX and LINE_CAP are absent because
# this backend keeps both defaults -- which is the whole point of the shape.
CFLAGSADAM = -DBODY_COLS=32 -DBODY_ROWS=320 -DENT_SUBJ_LEN=48
CFLAGSADAM += -DFRM_NBODY=48 -DFRM_VBODY=12 -DFRM_BODY_COLS=32

# Keep in step with CFLAGS_EXTRA_MSDOS. The storage shape is the Apple's
# 78-column one; only BODY_ROWS distinguishes hosttestdos from hosttest80.
CFLAGSDOS = -DBODY_COLS=78 -DBODY_ROWS=400 -DLINE_CAP=256 -DENT_SUBJ_LEN=128
CFLAGSDOS += -DFRM_NBODY=56 -DFRM_VBODY=14 -DFRM_BODY_COLS=76

# The MS-DOS build wraps at runtime: the same binary stores 78-column rows and
# wraps to 38 when the machine boots in 40 columns. This is the only shape
# where WRAP_COLS and BODY_COLS differ, so it is the only one that covers the
# GM_RT_COLS hook and a wrap far narrower than its stride.
CFLAGSDOS40 = $(CFLAGSDOS) -DGM_RT_COLS -DGM_TEST_COLS=38

# Keep in step with CFLAGS_EXTRA_NES. The NES is the one shape whose body is
# not an array: GM_FAR_BODY keeps the rows in CHR-RAM, and farbody.c stands in
# for the store with the same unterminated 64-byte rows plus fences and
# poisoned copies. Every assertion above runs through body_row() and so
# covers the far path as well; test_farbody() adds what only it can get
# wrong. 64 columns is also the widest wrap of any 6502 shape.
CFLAGSNES = -DGM_FAR_BODY -DIDX_MAX=10 -DENT_SUBJ_LEN=96 -DBODY_COLS=64
CFLAGSNES += -DBODY_ROWS=1728 -DLINE_CAP=256 -DMSG_ROWS=20
CFLAGSNES += -DFRM_NBODY=32 -DFRM_VBODY=10 -DFRM_BODY_COLS=62

# Keep in step with CFLAGS_EXTRA_H89-CPM (and its H89_BODY_ROWS). The H89's
# 76-column wrap is the only one that is neither the Apple's 78 nor a
# 32/40-column screen: the reader's frame takes two columns each side.
CFLAGSH89 = -DBODY_COLS=76 -DBODY_ROWS=160 -DLINE_CAP=256 -DENT_SUBJ_LEN=128
CFLAGSH89 += -DFRM_NBODY=42 -DFRM_VBODY=14 -DFRM_BODY_COLS=75

# Keep in step with CFLAGS_EXTRA_ZXSPECTRUM. The Adam's 32 columns and
# portable sixteen entries again, but a fourteen-line form window over the
# same 48 lines, and 224 body rows. GM_BODY_AT stays out: on the host the
# body is an ordinary array, which is all the shape needs.
CFLAGSZX = -DBODY_COLS=32 -DBODY_ROWS=224 -DENT_SUBJ_LEN=48
CFLAGSZX += -DFRM_NBODY=48 -DFRM_VBODY=14 -DFRM_BODY_COLS=32

# Keep in step with FLAGS_24 and FLAGS_48 in tools/osi/build.mk (the
# Challenger 1P's two layouts, and its ENT_SUBJ_LEN). 24 columns is the
# narrowest wrap of any shape, and its 24-column form the narrowest line;
# both keep IDX_MAX at 10.
CFLAGSC1P24 = -DBODY_COLS=24 -DBODY_ROWS=268 -DENT_SUBJ_LEN=64 -DIDX_MAX=10
CFLAGSC1P24 += -DMSG_ROWS=18 -DFRM_NBODY=48 -DFRM_VBODY=18 -DFRM_BODY_COLS=24
CFLAGSC1P48 = -DBODY_COLS=48 -DBODY_ROWS=137 -DENT_SUBJ_LEN=64 -DIDX_MAX=10
CFLAGSC1P48 += -DMSG_ROWS=9 -DFRM_NBODY=32 -DFRM_VBODY=8 -DFRM_BODY_COLS=48

SRC = hosttest.c ../src/wrap.c ../src/sanitize.c ../src/body.c ../src/date.c \
      ../src/form.c ../src/tick.c

all: hosttest hosttest80 hosttest32 hosttestadam hosttestdos hosttestdos40 \
     hosttestnes hosttesth89 hosttestzx hosttestc1p24 hosttestc1p48
	./hosttest
	./hosttest80
	./hosttest32
	./hosttestadam
	./hosttestdos
	./hosttestdos40
	./hosttestnes
	./hosttesth89
	./hosttestzx
	./hosttestc1p24
	./hosttestc1p48

# Makefile is a prerequisite because the shapes are defined in it: editing
# CFLAGS32 to match a backend and getting a stale binary that still asserts the
# old width is a confusing way to spend ten minutes.
DEPS = $(SRC) ../src/gmail.h Makefile farbody.c

hosttest: $(DEPS)
	$(CC) $(CFLAGS) -o $@ $(SRC)

hosttest80: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGS80) -o $@ $(SRC)

hosttest32: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGS32) -o $@ $(SRC)

hosttestadam: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGSADAM) -o $@ $(SRC)

hosttestdos: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGSDOS) -o $@ $(SRC)

hosttestdos40: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGSDOS40) -o $@ $(SRC)

hosttestnes: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGSNES) -o $@ $(SRC) farbody.c

hosttesth89: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGSH89) -o $@ $(SRC)

hosttestzx: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGSZX) -o $@ $(SRC)

hosttestc1p24: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGSC1P24) -o $@ $(SRC)

hosttestc1p48: $(DEPS)
	$(CC) $(CFLAGS) $(CFLAGSC1P48) -o $@ $(SRC)

clean:
	rm -f hosttest hosttest80 hosttest32 hosttestadam hosttestdos hosttestdos40 \
	      hosttestnes hosttesth89 hosttestzx hosttestc1p24 hosttestc1p48

.PHONY: all clean
