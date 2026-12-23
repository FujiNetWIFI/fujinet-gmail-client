; track.s -- the 610's floppy, drive A, read a track at a time: the
; overlays come off the program's disk (src/osic1p/ovl.c, tools/osi/
; mkdisk.py), as the boot track reads the program (M.U.L.E.'s
; src/osic1p/track.s).
;
;   uint8_t trk_read(uint8_t track)
;       Puts the head on track, waits for the index, finds the track's
;       OS-65D sector (43 57 track 58, then 76 01 pages), passes over
;       trk_skip of its pages and keeps the next trk_pages at trk_dest
;       (which moves on). 0: done; 1: no index came; 2: no sector; 3: the
;       sector is another track's (its header's track isn't trk_bcd, which
;       the caller sets: the head wasn't where trk_now said).
;   void trk_home(void)    the head out to track 0 (its sensor)
;   void trk_off(void)     the head up
;
; The 610: the PIA's port A reads the drive (bit 1 low at track 0, bit 7
; low in the index hole), port B drives it (bit 2 the direction, 1 out
; toward track 0; bit 3 steps on 1 -> 0; bit 7 the head, 0 down); the
; ACIA reads the track's bytes, 8E1, one every 88 us from the index on.
; The card that plays the disk holds the index off until it has the track
; (from the SD, or over the network), so the wait for it is long.
;
; Nothing else runs while a track is read: the card's TICK (8 bits of ms)
; is folded into plat.c's count here, at each page and while waiting, so
; the program's clock keeps the time a read takes; between steps,
; osi_poll runs (poll).

        .export _trk_read, _trk_home, _trk_off
        .export _trk_now, _trk_dest, _trk_skip, _trk_pages, _trk_bcd
        .import _osi_tick_last, _osi_ms_pending, _osi_poll

FLOPIN  = $C000                 ; PIA port A
FLOPOT  = $C002                 ; PIA port B
ACIA    = $C010
ACIADAT = $C011
TICK    = $C202

PB_IDLE = $FF                   ; head up
PB_IN   = $7B                   ; head down, stepping in
PB_OUT  = $7F                   ; head down, stepping out
PB_STEP = $08

INDEX_WAIT = 20                 ; x 256 ms for the index (the card may fetch the track)

.segment "ZEROPAGE"
_trk_dest: .res 2

.segment "BSS"
_trk_now:   .res 1
_trk_bcd:   .res 1             ; the track asked for, in BCD (as its header has it)
_trk_skip:  .res 1
_trk_pages: .res 1
target:     .res 1
count:      .res 1
waited:     .res 2
tries:      .res 2

.segment "CODE"

; The TICK since the last look, added to the ms plat.c hasn't counted.
; Keeps X and Y.
fold:   lda TICK
        pha
        sec
        sbc _osi_tick_last
        clc
        adc _osi_ms_pending
        sta _osi_ms_pending
        bcc @same
        inc _osi_ms_pending+1
@same:  pla
        sta _osi_tick_last
        rts

; plat.c's osi_poll -- the clock and the keyboard -- between the head's
; steps, where nothing is timed (ovl.c runs it between tracks too), so a
; key tapped while an overlay comes in is taken more often than not. Not
; in a sector (the ACIA has a byte every 88 us, and a scan takes longer),
; nor in the wait for the index (a scan can outlast its pulse: the read
; then starts mid-track and finds no sector). Keeps X and Y.
poll:   txa
        pha
        tya
        pha
        jsr _osi_poll
        pla
        tay
        pla
        tax
        rts

; About 1.3 ms times X (at 1 MHz).
delay:  ldy #$F8
@inner: dey
        bne @inner
        jsr poll
        dex
        bne delay
        rts

; One step: A is PB_IN or PB_OUT.
step:   sta FLOPOT
        eor #PB_STEP
        sta FLOPOT
        eor #PB_STEP
        sta FLOPOT
        ldx #10
        jmp delay

_trk_off:
        lda #PB_IDLE
        sta FLOPOT
        rts

_trk_home:
        lda #PB_OUT
        sta FLOPOT
        ldx #32
        jsr delay
        lda #90                 ; (more than any disk has)
        sta count
@out:   lda FLOPIN
        and #$02
        beq @there
        lda #PB_OUT
        jsr step
        dec count
        bne @out
@there: lda #0
        sta _trk_now
        rts

_trk_read:
        sta target
        lda #PB_OUT             ; head down
        sta FLOPOT
@seek:  lda _trk_now
        cmp target
        beq @on
        bcc @in
        dec _trk_now
        lda #PB_OUT
        jsr step
        jmp @seek
@in:    inc _trk_now
        lda #PB_IN
        jsr step
        jmp @seek

; The index, then its end: about five seconds at most
@on:    ldx #10
        jsr delay
        lda #0
        sta waited
        sta waited+1
@hole:  jsr wait1
        bcs @late
        lda FLOPIN
        bmi @hole
@after: jsr wait1
        bcs @late
        lda FLOPIN
        bpl @after
        lda #$03                ; the ACIA reset, then 8E1
        sta ACIA
        lda #$58
        sta ACIA

        jmp @mark0
@late:  jmp @none

; 43 57 (track) 58, within a few hundred bytes
@mark0:
        lda #0
        sta tries
        lda #2
        sta tries+1
@mark:  jsr more
        bcs @nosec
        jsr getb
        cmp #$43
        bne @mark
        jsr getb
        cmp #$57
        bne @mark
        jsr getb                ; the track (BCD): the one meant?
        cmp _trk_bcd
        bne @wrong
        jsr getb
@sect:  jsr more
        bcs @nosec
        jsr getb                ; 76 (number) (pages)
        cmp #$76
        bne @sect
        jsr getb
        jsr getb
        sta count
        jsr fold

; The pages passed over, then the ones kept
        ldx _trk_skip
        beq @keep
@drop:  ldy #0
@dropb: jsr getb
        iny
        bne @dropb
        jsr fold
        dec count
        beq @done
        dex
        bne @drop
@keep:  ldx _trk_pages
        beq @done
@page:  ldy #0
@byte:  lda ACIA
        lsr a
        bcc @byte
        lda ACIADAT
        sta (_trk_dest),y
        iny
        bne @byte
        jsr fold
        inc _trk_dest+1
        dec count
        beq @done
        dex
        bne @page
@done:  lda #0
        rts
@none:  lda #1
        rts
@nosec: lda #2
        rts
@wrong: lda #3
        rts

; Carry set when the index wait is over: a ms at a time (the TICK moved).
wait1:  lda TICK
        cmp _osi_tick_last
        beq @same
        jsr fold
        inc waited
        bne @same
        inc waited+1
        lda waited+1
        cmp #INDEX_WAIT
        bcs @over
@same:  clc
        rts
@over:  sec
        rts

; Carry set once the search has looked at too many bytes.
more:   lda tries
        bne @dec
        lda tries+1
        beq @over
        dec tries+1
@dec:   dec tries
        clc
        rts
@over:  sec
        rts

getb:   lda ACIA
        lsr a
        bcc getb
        lda ACIADAT
        rts
