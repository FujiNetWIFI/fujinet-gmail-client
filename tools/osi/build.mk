# tools/osi/build.mk -- Gmail for the Challenger 1P with the FujiNet card
# (cc65 -t osic1p). From the Makefile: `make osic1p`.
#
#   make -f tools/osi/build.mk FNLIB_OSI=DIR     r2r/osic1p/gmail.65d
#   ... XFLAGS=-D...  NAME=...                   more flags: build/osic1p/NAME.65d
#
# Two programs of one source, one for each of the C1P's screens (24 x 24,
# and the Series II's 48 x 12: src/osic1p/osi.h's OSI_LAYOUT), both on the
# one disk; the boot track picks the one CONFIG's setting names. Each has
# two overlays (src/osic1p/ovl.c): the inbox's and the reader's painters
# with the fetching and the wrapping, and the compose form with the send.
# FNLIB_OSI is fujinet-lib with its osic1p target built (r2r/osic1p).

CL65 := cl65
FNLIB_OSI ?= $(HOME)/Workspace/fnlib-osic1p
NAME ?= gmail
XFLAGS ?=
GM_LOOK ?= 0
.DEFAULT_GOAL := all

# The two screens' shapes (gmail.h's knobs): ten messages a page on both.
# BODY_ROWS fills what the program leaves of MAIN (tools/osi/ovlcheck.py
# says how much is left after a link): about 7,000 characters of a message
# in both layouts. The canned build (GM_FAKE_DATA, the rig's) has the same:
# it links none of the network, but its sample mail's code makes the list's
# overlay a page longer.
BODY_ROWS_24 ?= 268
BODY_ROWS_48 ?= 137
ifneq (,$(findstring GM_FAKE_DATA,$(XFLAGS)))
OVLSIZE ?= 0x1700
else
OVLSIZE ?= 0x1600
endif
FLAGS_24 := -DOSI_LAYOUT=24 -DIDX_MAX=10 -DMSG_ROWS=18 -DBODY_COLS=24 \
	-DBODY_ROWS=$(BODY_ROWS_24) -DFRM_NBODY=48 -DFRM_VBODY=18 -DFRM_BODY_COLS=24
FLAGS_48 := -DOSI_LAYOUT=48 -DIDX_MAX=10 -DMSG_ROWS=9 -DBODY_COLS=48 \
	-DBODY_ROWS=$(BODY_ROWS_48) -DFRM_NBODY=32 -DFRM_VBODY=8 -DFRM_BODY_COLS=48

ifdef LAYOUT
# ---- one layout's program ----------------------------------------------
B := build/osic1p/$(NAME)-$(LAYOUT)
# The message's rows, BODY_ROWS of BODY_COLS + 1, right under the window
# (gmail.h's GM_BODY_AT; gmail.cfg's __BODYADDR__, the end of MAIN)
BODY_BYTES := $(shell expr $(BODY_ROWS_$(LAYOUT)) \* \( $(LAYOUT) + 1 \))
BODY_AT := $(shell python3 -c 'print(hex(0x8000 - $(OVLSIZE) - $(BODY_BYTES)))')
LDFLAGS_OVL := -Wl -D,__OVLSIZE__=$(OVLSIZE) -Wl -D,__BODYSIZE__=$(BODY_BYTES)
CFLAGS := -t osic1p -Os -Cl -Isrc -Isrc/osic1p -I$(FNLIB_OSI)/include \
	$(FLAGS_$(LAYOUT)) -DENT_SUBJ_LEN=64 -DGM_RXBUF=256 -DGM_PROGRESS_UI \
	-DGM_BODY_AT=$(BODY_AT) -DGM_LOOK=$(GM_LOOK) $(XFLAGS)
ASFLAGS := -t osic1p --asm-define OSI_LAYOUT=$(LAYOUT)

SHARED := $(wildcard src/*.c)
PLAT := $(wildcard src/osic1p/*.c src/osic1p/*.s)
OBJ := $(patsubst %,$(B)/%.o,$(basename $(SHARED) $(PLAT)))

OV1 := --code-name OVERLAY1 --rodata-name OVERLAY1 --data-name OVERLAY1
OV2 := --code-name OVERLAY2 --rodata-name OVERLAY2 --data-name OVERLAY2
LOW := --bss-name LOWBSS

# Where each module's parts go (see the cfg). The message's rows are at
# BODY_AT, whatever overlay is in; the overlays' own
# variables are in the window after them (OV1BSS, OV2BSS), but for hwm.c's,
# which last. net.c's fetches are in the list's overlay (GM_OVL_LIST: its
# pragmas), the rest of it resident. The doors (src/osic1p/ovl.c) have the
# portable names of the overlays' entries, which are built as ovl_*.
$(B)/src/body.o: SEG = $(OV1) $(LOW)
$(B)/src/wrap.o $(B)/src/sanitize.o $(B)/src/osic1p/ui_list.o: SEG = $(OV1) --bss-name OV1BSS
$(B)/src/form.o $(B)/src/osic1p/ui_form.o: SEG = $(OV2) --bss-name OV2BSS
$(B)/src/compose.o: SEG = $(OV2) --bss-name OV2BSS \
	-Dcompose_new=ovl_compose_new -Dcompose_reply=ovl_compose_reply \
	-Dcompose_forward=ovl_compose_forward
$(B)/src/net.o: SEG = $(LOW) -DGM_OVL_LIST \
	-Dgm_fetch_index=ovl_fetch_index -Dgm_fetch_body=ovl_fetch_body
$(B)/src/hwm.o: SEG = $(OV1) $(LOW) \
	-Dhwm_load=ovl_hwm_load -Dhwm_flags=ovl_hwm_flags -Dhwm_update=ovl_hwm_update
$(B)/src/main.o $(B)/src/clock.o $(B)/src/date.o $(B)/src/tick.o: SEG = $(LOW)
$(B)/src/osic1p/%.o: SEG = $(LOW)

HDRS := $(wildcard src/*.h src/osic1p/*.h)

# the flags in $(B)/flags, rewritten when they change, so the objects build again
$(B)/flags: FORCE
	@mkdir -p $(B)
	@echo '$(CFLAGS)' | cmp -s - $@ || echo '$(CFLAGS)' > $@

$(B)/%.o: %.c $(HDRS) $(B)/flags tools/osi/build.mk
	@mkdir -p $(dir $@)
	$(CL65) -c $(CFLAGS) $(SEG) -o $@ $<
$(B)/%.o: %.s $(B)/flags
	@mkdir -p $(dir $@)
	$(CL65) -c $(ASFLAGS) -o $@ $<

$(B)/gmail.bin: $(OBJ) src/osic1p/gmail.cfg $(FNLIB_OSI)/r2r/osic1p/fujinet.osic1p.lib tools/osi/ovlcheck.py
	$(CL65) -t osic1p -C src/osic1p/gmail.cfg $(LDFLAGS_OVL) -m $(B)/gmail.map -Ln $(B)/gmail.lbl \
		-o $@ $(OBJ) $(FNLIB_OSI)/r2r/osic1p/fujinet.osic1p.lib osic1p.lib
	python3 -I tools/osi/ovlcheck.py $(B)/gmail.map $(B) $$(( $(LAYOUT) + 1 ))

all: $(B)/gmail.bin

else
# ---- both, and the disk -------------------------------------------------
B := build/osic1p
all: build/osic1p/$(NAME).65d

build/osic1p/$(NAME).65d: FORCE
	$(MAKE) -f tools/osi/build.mk LAYOUT=24
	$(MAKE) -f tools/osi/build.mk LAYOUT=48
	@mkdir -p $(B)
	ca65 -o $(B)/boot.o tools/osi/boot.s
	ld65 -C tools/osi/boot.cfg -S 0x0E00 -o $(B)/boot.bin $(B)/boot.o
	python3 -I tools/osi/mkdisk.py --boot $(B)/boot.bin \
		--prog24 $(B)/$(NAME)-24/gmail.bin --prog48 $(B)/$(NAME)-48/gmail.bin -o $@
	@if [ "$(NAME)" = gmail ] && [ -z "$(XFLAGS)" ] && [ "$(GM_LOOK)" = 0 ]; then \
		mkdir -p r2r/osic1p && cp $@ r2r/osic1p/gmail.65d; fi
endif

.PHONY: all FORCE
FORCE:
