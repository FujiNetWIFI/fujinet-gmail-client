; scr.s -- text onto the C1P's screen, straight into its memory.
;
;   void scr_put(void)
;       scr_len cells from (scr_row, scr_col): the characters of the string
;       at scr_src up to its NUL, then scr_pad for the rest; and when the
;       630's colour is on, scr_color into each cell's colour nibble. Then
;       the clock and the keyboard (osi_poll), so a screen drawn a row at a
;       time never keeps a tap waiting.
;
; The arguments are in zero page rather than on cc65's stack (screen.c sets
; them). A string's characters are ASCII; the ROM's glyphs (chgsup2) are
; ASCII too, but for three: its | is at $7D, } at $7C and ~ at $7F, so
; those swap here, a control byte or DEL is a space, and a byte from $80 up
; is the ROM's own graphic (the program's pictures and rules). (cc65's
; osic1p target makes the same swap in a string literal: the program's own
; text has none of the three.)
;
; OSI_LAYOUT (24 or 48, from the build) picks the rows' places: a TV shows
; the 32 x 32 screen's cells from $D085, or the 64 x 16's from $D08B.

        .export _scr_put
        .export _scr_row, _scr_col, _scr_len, _scr_color, _scr_pad, _scr_src
        .import _osi_color, _osi_poll

.if OSI_LAYOUT = 48
ROWS    = 12
VFIRST  = $D08B
VSTRIDE = 64
.else
ROWS    = 24
VFIRST  = $D085
VSTRIDE = 32
.endif

.segment "ZEROPAGE"

_scr_row:   .res 1
_scr_col:   .res 1
_scr_len:   .res 1
_scr_color: .res 1
_scr_pad:   .res 1
_scr_src:   .res 2
dst:        .res 2

.segment "RODATA"

rowlo:
.repeat ROWS, I
        .byte <(VFIRST + I * VSTRIDE)
.endrepeat
rowhi:
.repeat ROWS, I
        .byte >(VFIRST + I * VSTRIDE)
.endrepeat

; ASCII $7C-$7F: | } ~ DEL
high:   .byte $7D, $7C, $7F, $20

.segment "CODE"

_scr_put:
        ldx _scr_row
        lda rowlo,x
        clc
        adc _scr_col
        sta dst
        lda rowhi,x
        adc #0
        sta dst+1

        ldy #0
@text:  cpy _scr_len
        beq @color
        lda (_scr_src),y
        beq @pad
        cmp #$20
        bcc @space
        cmp #$7C
        bcc @put
        cmp #$80
        bcs @put
        tax
        lda high-$7C,x
        jmp @put
@space: lda #$20
@put:   sta (dst),y
        iny
        bne @text

@pad:   lda _scr_pad
@fill:  cpy _scr_len
        beq @color
        sta (dst),y
        iny
        bne @fill

@color: lda _osi_color
        beq @done
        lda dst+1               ; the colour memory: $0400 on
        clc
        adc #$04
        sta dst+1
        ldy _scr_len
        beq @done
        lda _scr_color
@nib:   dey
        sta (dst),y
        bne @nib
@done:  jmp _osi_poll
