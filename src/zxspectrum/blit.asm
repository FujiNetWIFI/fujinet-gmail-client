; blit.asm -- text on the ZX Spectrum's screen, in the ROM's font (font.c).
;
; A cell is 8 bitmap bytes 256 apart: the bitmap's thirds put a character
; row's top bits (row AND 18h) in the address's high byte and its low bits
; (row AND 7) above the column. Its attribute is 5800h + row * 32 + column,
; whose low byte is the bitmap address's low byte again.
;
; Not screen.asm: MekkoGX builds screen.c and screen.asm into one screen.o.

    SECTION code_user

    PUBLIC  _blt_run
    PUBLIC  no_console

    PUBLIC  _blt_row
    PUBLIC  _blt_col
    PUBLIC  _blt_len
    PUBLIC  _blt_attr
    PUBLIC  _blt_bold
    PUBLIC  _blt_rule
    PUBLIC  _blt_text

    PUBLIC  _zx_font

; The font's RAM copy (font.c): the 768 bytes under the program, above the
; message body (budget.py's --body-top in the Makefile holds the body under
; it). Free once the tape's loader has run, as the body's RAM is.
    DEFC    _zx_font = 7D00h

; blt_run(): blt_len cells from (blt_row, blt_col), glyphs from blt_text up to
; its NUL and spaces after it, bold when blt_bold, a rule along the cells' top
; pixel row when blt_rule, every cell given blt_attr. A byte outside 20h-7Fh
; draws as '?'. The run must not pass column 31.
_blt_run:
    ld      a,(_blt_len)
    or      a
    ret     z
    ld      b,a
    ld      a,(_blt_row)
    ld      c,a
    and     18h
    or      40h
    ld      d,a                 ; 40h + (row AND 18h)
    ld      a,c
    and     7
    rrca
    rrca
    rrca                        ; (row AND 7) * 32
    ld      e,a
    ld      a,(_blt_col)
    or      e
    ld      e,a                 ; DE = the first cell's top bitmap line
    ld      a,c
    rrca
    rrca
    rrca
    and     3
    or      58h
    ld      (attr_high),a       ; 58h + row / 8
    ld      hl,(_blt_text)
    ld      (text_at),hl

next_cell:
    push    bc
    ld      hl,(text_at)
    ld      a,(hl)
    or      a
    jr      z,pad_cell          ; past the NUL: spaces, and stay there
    inc     hl
    ld      (text_at),hl
    cp      20h
    jr      c,not_glyph
    cp      80h
    jr      c,have_glyph
not_glyph:
    ld      a,'?'
    jr      have_glyph
pad_cell:
    ld      a,20h
have_glyph:
    sub     20h
    ld      l,a
    ld      h,0
    add     hl,hl
    add     hl,hl
    add     hl,hl
    ld      bc,_zx_font
    add     hl,bc               ; HL = the glyph's 8 bytes
    ld      a,(_blt_bold)
    or      a
    jr      nz,bold_cell

    ld      a,(hl)              ; plain: eight lines, unrolled
    ld      (de),a
    inc     hl
    inc     d
    ld      a,(hl)
    ld      (de),a
    inc     hl
    inc     d
    ld      a,(hl)
    ld      (de),a
    inc     hl
    inc     d
    ld      a,(hl)
    ld      (de),a
    inc     hl
    inc     d
    ld      a,(hl)
    ld      (de),a
    inc     hl
    inc     d
    ld      a,(hl)
    ld      (de),a
    inc     hl
    inc     d
    ld      a,(hl)
    ld      (de),a
    inc     hl
    inc     d
    ld      a,(hl)
    ld      (de),a
    inc     d
    jr      cell_drawn

bold_cell:
    ld      b,8                 ; bold: each line ORed with itself shifted right
bold_line:
    ld      a,(hl)
    ld      c,a
    srl     a
    or      c
    ld      (de),a
    inc     hl
    inc     d
    djnz    bold_line

cell_drawn:
    ld      a,d
    sub     8
    ld      d,a                 ; back to the cell's top line
    ld      a,(_blt_rule)
    or      a
    jr      z,cell_attr
    ld      a,0FFh
    ld      (de),a
cell_attr:
    ld      a,(attr_high)
    ld      h,a
    ld      l,e
    ld      a,(_blt_attr)
    ld      (hl),a
    inc     e                   ; the next column
    pop     bc
    djnz    next_cell
    ret

; The crt links a console driver whatever the program does. Nothing here
; prints through it, so the Makefile points it at this.
no_console:
    ret

    SECTION bss_user

_blt_row:       defs 1
_blt_col:       defs 1
_blt_len:       defs 1
_blt_attr:      defs 1
_blt_bold:      defs 1
_blt_rule:      defs 1
_blt_text:      defs 2
text_at:        defs 2
attr_high:      defs 1
