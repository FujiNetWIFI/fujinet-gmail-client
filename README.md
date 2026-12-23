# FujiNet Gmail client

A Gmail client for 8-bit machines — an inbox browser that can also compose,
reply and forward — talking to Gmail through a FujiNet's GMAIL network
adapter.

Two implementations live here:

- `intv/` — the original, in IntyBASIC for the Intellivision.
- `src/` — the C port. `src/` is portable across MekkoGX platforms; each target
supplies a backend under `src/<platform>/`. **Atari 8-bit**, **Apple //e
  (enhanced)**, the **NES** (on the FujiNet NES cartridge) and the **OSI
  Challenger 1P** (with the FujiNet card) are done in cc65, **Tandy Color Computer** in CMOC, **Coleco Adam**, the **Heathkit
  H89** (CP/M and HDOS) and the **ZX Spectrum** (48K and up, with the FujiNet
  card) in z88dk, and **MS-DOS** in Open Watcom.

The Apple II target is `apple2enh`. `apple2` is not a build of this: it is the
unenhanced machine, with no MouseText and a character generator that would
render the unread column as random inverse capitals.

There is **no authentication in this program**. The FujiNet's GMAIL adapter
uses the Google grant stored in FujiNet config — the user authorizes once in
the FujiNet Web UI and the firmware handles token refresh. The console never
sees a credential, which is why the whole client is four device-spec opens plus
a user interface.

---

## Screens

**Inbox** — 16 messages per page, the selected row in inverse video, an unread
marker in the gutter, and the selected entry spelled out in full underneath the
list.

Forty columns:

```
        Gmail  Inbox                         <- Gmail "M" in P/M graphics
 Aug 28 14:32                    1-16/137
 >* Alice Kim     Re: lunch tomorrow
  * Bob Chen      Invoice #22 is attached
    Carol Diaz    Standup notes

 Alice Kim: Re: lunch tomorrow
 RET:READ <>:PAGE C:NEW R:REFR ESC:QUIT
```

Thirty-two, where the mark is drawn in semigraphics and the unread column is a
real coloured chip rather than a character:

```
 ▞▚  GMAIL              INBOX      <- the Gmail M, in SG4
 ▚▞  AUG 29 09:32    1-11/137
 ■ ALICE KIM    RE: LUNCH TOMORRO  <- ■ = solid Gmail red, unread
 ■ BOB CHEN     INVOICE #22 IS AT
   CAROL DIAZ   STANDUP NOTES
 ALICE KIM: RE: LUNCH TOMORROW     <- the selection, spelled out
 ENT:RD C:NEW <>:PG R:REF Q:QUIT
```

Eighty, where the date becomes a column of its own:

```
 M  Gmail   Inbox                                                    <- inverse app bar
                                                            1-16/137
 ◆> Aug 28 14:32  Alice Kim            Re: lunch tomorrow and the thing after
 ◆  Aug 28 09:15  Bob Chen             Invoice #22 is attached
    Aug 27 22:04  Carol Diaz           Standup notes for Thursday
  ──────────────────────────────────────────────────────────────────────────
  Re: lunch tomorrow and the thing after it
  from Alice Kim
 RET⏎:READ   ↑↓:MOVE   ◀▶:PAGE   C:COMPOSE   R:REFRESH   ESC:QUIT
```

Thirty-two again on the Adam, but with five more rows and no hint bar, because
the SmartKeys carry that:

```
 M  Gmail                  Inbox   <- white envelope on a red app bar
 Aug 30 09:32       1-16/137       <- a gray rule row
 # Alice Kim    Re: lunch tomorr   <- # = solid Gmail red, unread
 # Bob Chen     Invoice #22 is a
   Carol Diaz   Standup notes
   ... sixteen rows, the Atari's page size at the CoCo's width
 Alice Kim: Re: lunch tomorrow     <- the selection, spelled out
 and the thing after it
 [Read][Prev Pg][Next Pg][Refresh][New][Quit]   <- the SmartKeys band
```

MS-DOS renders the forty- and eighty-column layouts above and is the one
machine that decides *at runtime* which: the same `GMAIL.EXE` inherits
whatever video mode it is started in — 40×25 in modes 0/1, 80×25 in modes 2/3,
and the MDA's mode 7 — and picks the Atari's layout or the Apple's to match,
with a 25th row over the Apple's 24 spent on the content band. The chrome is
CP437's own furniture (the ◆ unread diamond, real arrows in the hint bar, a
single-line rule), the colour modes get an EDIT.EXE-family look with the hint
bar pulled to Gmail red, and mode 7 is where the MDA earns its own column:
intensity for unread rows, reverse video for the bars, and a real underline
under the reader's subject — the one attribute no other adapter has.

The H89 is the Apple's eighty columns drawn with the H19 terminal's own line
characters, and a 25th line that holds the keys, their caps in reverse:

```
 ┌──┐ Gmail                                                              Inbox
 │╲╱│ 137 messages
 └──┘ 3 unread on this page                                               10:15
──┤ Date ├──────┬─┤ From ├─────────────┬─┤ Subject ├────────────────────────────
●→ Aug 29 09:32 │ Alice Kim            │ Re: lunch tomorrow
●  Aug 29 07:02 │ Bob Chen             │ Invoice #22 is attached
   Aug 29 04:32 │ Carol Diaz           │ Standup notes
────────────────┴──────────────────────┴──────────────────────────┤ 1-16/137 ├──
  Re: lunch tomorrow
  from Alice Kim
 RETURN Read  ^v Move  <> Page  BLUE Compose  GRAY Refresh  Q Quit
```

Row 0 is a reverse app bar with the mark as a notch of normal video in it and
the folder as another, the way the Google Calendar client on the same machine
shows its active view. The list is a ruled table whose column lines run
through the selection bar; the reader puts the message in a frame with the
page set into its bottom edge; the form frames the body the same way and puts
the terminal's own block cursor at the edit point.

**Compose / reply / forward** — one form serves all three: a To and a Subject
field, then the body as line fields on the same editor. Printable keys insert
at the cursor, backspace deletes before it, `RETURN` moves down a line, and
leaving with anything typed asks `Send? (Y/N)` — the close of the write channel
is what actually sends.

The body **wraps forward**: a line that fills pushes its trailing word down to
the line below and the cursor goes with it, so typing straight through the
right margin does the obvious thing. Nothing ever comes back up — a delete that
pulled the next line's first word onto this one would rewrite text nobody
touched, and `RETURN` here is a hard break the user typed, so there is no
paragraph for a reflow to be about. A word longer than a whole line is
hard-split a character at a time, the same answer `wrap.c` gives the reader.

The body also **scrolls**: `FRM_NBODY` lines of storage behind a window of
`FRM_VBODY`, which is what the screen has room for. `compose.c` owns both
scrolls, horizontal and vertical, and hands each backend a windowed slice and a
slot to paint it in — so a backend lays out `FRM_VBODY` rows and never learns
how many the form actually holds. Growing the body is a constant in the
`Makefile` and nothing anywhere else.

Forty columns, twelve body rows of forty-eight:

```
        Gmail  New message         14:32
 To   someone@example.com
 Subj Hello from an Atari

 The body, wrapping as you type and
 scrolling when it runs past the
 twelfth row.

              Send? (Y/N)              <- after ESC with content
 RET:NEXT  ^v:FIELD  ESC:DONE
```

Thirty-two, uppercase because the 6847 has nothing else, six rows of
twenty-four:

```
 REPLY                      14:32
 TO
 SU
 THANKS, SEE YOU AT NOON.

 BLANK TO/SU = REPLY DEFAULTS
 ENT:NEXT LFT:DEL BRK:DONE
```

A **reply** opens with everything blank, and blank means "take the defaults":
the adapter fills the original's sender (its `Reply-To`, else `From`) and a
`Re:` subject at send time, and threads the reply into the conversation.
Typing either field overrides the default; erasing it again restores it. Only
the body is required.

A **forward** is assembled by the client — the adapter has no forward
operation. The Subject arrives prefilled `Fwd: <original>` (editable), To is
required, and the typed body becomes an optional introduction; at send time
the client appends a separator block and the original message as it was
wrapped for this screen:

```
 fyi -- see below

 ---------- Forwarded message ----------
 From: Alice Kim
 Date: Aug 28 14:32
 Subject: Re: lunch tomorrow

 <the message, at this screen's wrap width>
```

The adapter caps a draft at 16K; a forward that would exceed it is cut at a
row boundary and ends with `[forwarded message truncated]` rather than
tripping the device-side cap, which would poison the whole draft.

**Splash / busy / error** — flat screens with the logo. The error screen names
the failure and shows the raw codes beneath it (`open code 212 dev 144`), which
is the difference between a reportable bug and "it just says error". The two
write opens carry different stage names, `open` for a compose and `reply` for a
reply, because they fail for entirely unrelated reasons: a compose open does no
upstream work at all, and a reply open resolves the target message and can come
back `170` when it no longer exists.

**The wall clock** — `HH:MM` in local time, on the inbox, the reader and the
compose form. `src/clock.c` reads the FujiNet once at boot and again every half
hour; `src/tick.c` advances it off the machine's own frame counter in between,
and repaints only when the displayed minute changes. It costs no extra device
call: the time of day is four fields of the ISO string `clock.c` already parses
for the timezone offset and the year.

The obligation that comes with it is on the backends. A blocking key read is
now a poll around `plat_vsync()` and `clock_pump()`, so the count keeps rising
and the screen keeps repainting while a user sits on one — on the Apple II and
the Adam, which count their own frames, the poll *is* the counter. What none of
them cover is a transfer: nobody pumps anything while fujinet-lib is talking to
the device, and on the CoCo the DriveWire read masks interrupts so `TIMER`
itself stops. The half-hour resync is what bounds that drift, and the answer it
resyncs to is the FujiNet's rather than this program's.

Twenty-four, the Challenger 1P's (and its Series II's 48x12, a row a message),
where ten messages take two rows each, as Gmail's phone app lists them, and
each sender has an initial on a tile of colour:

```
 ▙▟ Gmail          10:15       <- the M, in the ROM's graphics
 ▌▐ Inbox       1-10/137
 A Alice Kim      Aug 29       <- unread black, read grey (or ◆ / ▶)
   Re: lunch tomorrow
 B Bob Chen       Aug 29
   Invoice #22 is attache
 RET Read U/D Move <> Pg
 C New R Refresh ESC Quit
```

There is no clock on the flat screens, which are exactly the screens that are up
while a transfer is running: it would be showing a time that had stopped.

### Keys

| Key | Inbox | Reader |
|---|---|---|
| `↑` | previous message, refetching past the top | scroll up one line |
| `↓` | next message, refetching past the bottom | scroll down one line |
| `←` | previous page | page up |
| `→` | next page | page down |
| `RETURN` | open the message | — |
| `ESC` | quit | back to the inbox, without refetching |
| `R` | refresh from the top | reply |
| `C` | compose a new message | — |
| `F` | — | forward |

`R` means refresh in the inbox and reply in the reader — the two never share a
screen, and the `CLEAR`-style keys stay refresh outright everywhere they
exist. Compose works from an empty inbox too.

Inside the form, printable keys type; `RETURN` moves to the next field, the
vertical arrows move between fields, the horizontal ones move the cursor where
the keyboard has them, backspace erases, and `ESC` leaves — silently when
nothing was typed, through the `Send? (Y/N)` ask otherwise. Moving past the
bottom of the body window scrolls it; there is no separate key for scrolling,
because the cursor is the only thing that ever needs to be on screen.

The Atari's cursor keys need `Ctrl` held, which is a lot to ask while browsing a
mailbox, so the bare keycaps those arrows live on — `-` `=` `+` `*` — work too.
An enhanced //e has real arrow keys and needs no such workaround. Inside the
form the bare aliases deliberately do **not** apply — there they are text an
address might need — so field movement is the real `Ctrl`-arrows; `BACK S`
erases. On the Apple, `DELETE` erases and the left arrow moves the cursor,
which is what it does in every Apple editor.

The Adam has all of these on the keyboard, and the six SmartKeys above it in
parallel: `Read` `Prev Pg` `Next Pg` `Refresh` `New` and `Quit` on the inbox,
`Pg Up` `Pg Dn` `Reply` `Fwd` and `Back` in the reader — the reader trades its
redundant `Up`/`Down` caps for the two new actions — and `Up` `Down` `Send`
`Done` on the form, where `Send` skips the ask that `Done` poses. A SmartKey
is discoverable and a keystroke is fast, and there is no reason to make anyone
choose. `UNDO` joins `ESC` as back, and `CLEAR` stays refresh.

A CoCo has no `ESC` key, so **`BREAK`** backs out of the reader — what every
FujiNet CoCo client does — and **`Q`** quits, rather than one key doing both.
That is an improvement rather than a concession: the key that leaves the program
is never one keystroke away from the key that leaves a message. `CLEAR` stays
refresh, mirroring the Atari's use of its own `CLEAR`. In the form, `BREAK`
leaves and the **left arrow erases** — BASIC's own convention, and with it
spent there is no key left to walk the cursor: editing is append-and-backspace,
in uppercase, because the 6847 has no lowercase to type or show.

The NES has a controller and, optionally, a Famicom keyboard on the expansion
port -- Nintendo's Family BASIC keyboard or the Subor -- found at start-up and
then read alongside the pad, so either works at any moment:

| Button | Inbox | Reader | Form |
|---|---|---|---|
| d-pad | move, page at the edges; `◄►` page | line / page | move on the on-screen keyboard |
| `A` | open | reply | type the key under the cursor |
| `B` | — | back | delete (repeats when held) |
| `START` | compose | forward | done: `Send?` if anything was typed |
| `SELECT` | refresh | — | next keyboard page: `abc`, `ABC`, `#+=` |

At the `Send?` ask, `A` sends, `START` discards and `B` goes back to editing.
The on-screen keyboard's bottom row carries `SPACE`, `◄` `►` (the cursor),
`DEL`, `NEXT` (next field), the page key, `SEND` (send without the ask) and
`DONE`. A keyboard does what every other machine's does -- arrows, `RETURN` to
open, `ESC` (or `BS`) back, `C` compose, `R` reply or refresh, `F` forward,
`CLR HOME` refresh -- and in the form it types, `RETURN` or `TAB` for the next
field and `ESC` for done. Nothing quits: the console has nowhere to go back to,
and `RESET` starts the program over.

MS-DOS takes the CoCo's split — `ESC` backs out of the reader and is inert in
the inbox, `Q` quits — and adds `PgUp`/`PgDn` as aliases for the page keys,
because they are free on this keyboard and they are what a DOS user's fingers
already do in a reader. On the PCjr the arrows themselves need the `Fn` shift,
so the aliases are no worse there than anything else. In the form, `TAB` joins
`RETURN` as next-field, because that is what a DOS user's fingers do in any
form.

The H89 takes the same split — `ESC` backs out and is inert in the inbox, `Q`
quits — and gives the H19's coloured keys the meanings they have in the
Google Calendar client on the same machine: **`BLUE`** composes (a new one),
**`RED`** replies in the reader (act on this one; it does nothing in the
inbox), and **`GRAY`** — or `f5`, or `HOME`, the calendar's "today" — goes back
to the top of the inbox. `C`, `R` and `F` work as everywhere else. The keypad
sends the arrows, `9` and `3` page as `PgUp`/`PgDn` would, and the 25th line
names the keys each screen takes. In the form, `TAB` joins `RETURN`, `DELETE`
and `BACKSPACE` both erase, and `BLUE` sends without the `Send? (Y/N)` ask.

The ZX Spectrum uses its own keys and names them in its last two rows. The
arrows are `CAPS SHIFT` with `5`–`8`, and in the inbox and reader `5`–`8` alone
work too. `ENTER` opens and goes back, and so do `BREAK` (`CAPS SHIFT`+`SPACE`)
and `EDIT` (`CAPS SHIFT`+`1`). `C`, `R` and `F` work as everywhere else, and
`Q` resets the card into CONFIG. A Kempston joystick moves and pages, and its
fire button opens. In the form, `SYMBOL SHIFT` types the symbols printed in red
on the keys (`SYMBOL SHIFT`+`2` is `@`), `DELETE` erases, `CAPS SHIFT`+`2` is
caps lock, `BREAK` leaves, and `SYMBOL SHIFT`+`ENTER` sends without the ask, as
Ctrl+Enter does in Gmail. The arrows and `DELETE` repeat when held.

The Challenger 1P has no arrow keys, and takes the letters its CONFIG takes:
**`U`** and **`D`** (or `LINE FEED`) move and scroll, `<` `>` (or `,` `.`)
page, and `SPACE` pages forward in the reader. `RETURN` opens, `ESC` backs out
of the reader and quits from the inbox, back to CONFIG through the ROM's
`D/C/W/M` (`Q` quits too). `C`, `R` and `F` work as everywhere else. In the
form the moves are WordStar's: `CTRL`-`E` `X` `S` `D` up, down, left and
right; `RETURN` goes to the next line, `RUB OUT` deletes, `ESC` leaves through
the ask, and `CTRL`-`RETURN` sends without it. The keys are the machine's own:
with `SHIFT LOCK` down (where it rests) letters come out in capitals, with it
up in lower case, and `SHIFT` gives capitals. The second sign on a key — `!`
on `1`, `@` on `0`, `+` on `;`, `_` on `O`, `[ \ ] ^` on `K` `L` `M` `N` —
comes with the right `SHIFT` always, and with the left one when it isn't
making a capital: as the ROM's own routine gives them. Held keys repeat.

---

## Building

Needs cc65 on `PATH`. `FUJINET_LIB` in the `Makefile` points at a local
fujinet-lib checkout; it also accepts a version number, a zip, or a git URL,
and if left empty it downloads the latest release.

```sh
make atari/product      # -> r2r/atari/gmail.com   (an XEX despite the extension)
make atari              # also builds a bootable .atr

make apple2enh/product  # -> r2r/apple2enh/gmail.a2s   (AppleSingle)
make apple2enh          # also builds a bootable ProDOS gmail.po

make coco               # -> r2r/coco/gmail.bin and gmail.dsk

defoogi make adam FUJINET_LIB=   # -> r2r/adam/gmail.ddp

defoogi make msdos FUJINET_LIB=  # -> r2r/msdos/gmail.exe and gmail.img

make nes                # -> r2r/nes/gmail.nes   (MMC3, 128K PRG + 128K CHR-RAM)
make h89-fnlib                   # once, and after any fujinet-lib change
defoogi make h89-cpm             # -> r2r/h89-cpm/gmail.com and gmail.h8d
defoogi make h89-hdos            # -> r2r/h89-hdos/gmail.abs and gmail.h8d
```

The NES build needs Python 3 for the art (`tools/nes/mkgfx.py` turns
`assets/nes/font4x8.txt` and `sprites.txt` into `gen/nes/`) and a checkout of
[fujinet-lib-experimental](https://github.com/FujiNetWIFI/fujinet-lib-experimental)'s
`add-nes` branch, which `tools/nes/mkfnlib.sh` compiles into
`build/fnlib-nes/` -- `FNLIB_NES` in the `Makefile` names it, and defaults to
`~/Workspace/fujinet-lib-experimental`. `tools/nes/checkrom.py` runs after the
link and deletes an image that is missing the cartridge's `FUJI` claim, has its
reset vector outside the fixed banks, or has any read-modify-write instruction
aimed at the mailbox's write-only pages.

The CoCo build needs `cmoc` and `decb` (from
[toolshed](https://github.com/nitros9project/toolshed)) rather than cc65. Its
disk holds `GMAIL.BIN` and nothing else; start it with

```
LOADM"GMAIL":EXEC
```

There is deliberately no `AUTOEXEC.BAS` to do that for you — neither way of
putting one on the disk survives contact with Disk BASIC, and the Makefile says
why at length.

The Adam build is the one that cannot run on the host, and the only one whose
command line differs. It needs `zcc` from [z88dk](https://z88dk.org/) with
[eoslib](https://github.com/tschak909/eoslib) and
[smartkeyslib](https://github.com/tschak909/smartkeyslib) installed into it,
which is what the `defoogi` container already carries — and because defoogi
mounts the project directory and nothing else, the absolute `FUJINET_LIB` above
does not exist inside it. `FUJINET_LIB=` blanks it for that one build, so
`fnlib.py` downloads the archive into the project's own `_cache/` instead; the
other three platforms keep the local checkout and keep building on the host.

`-create-app` hands the link to z88dk's `appmake`, which emits a 256 KB digital
data pack: a 1 KB boot block followed by 255 KB of payload, of which the boot
block loads as many 1 KB blocks as the linked image needs into `$0000` and jumps
there. `gmail_BOOTSTRAP.bin` is written alongside it and is *already* the first
kilobyte of the `.ddp` — nothing needs to be done with it.

The MS-DOS build is the Adam's situation again — `wcc` lives only in the
defoogi container, so `FUJINET_LIB=` blanks the absolute path the container
cannot see and `fnlib.py` downloads the msdos release archive into `_cache/`.
It is Open Watcom targeting the 8086 in the small model, so the binary runs on
everything from a PCjr up. The 360 KB `gmail.img` is a driver disk:
`GMAIL.EXE` plus `FUJINET.SYS`, `FUJIPRN.SYS`, the `CONFIG.SYS` that loads
them and `FCONFIG.COM`, built from a clone of
[fujinet-msdos](https://github.com/FujiNetWIFI/fujinet-msdos) inside the same
container run — named parts rather than that repo's own `disk` target, because
two of its subprojects now want `nasm`, which defoogi does not carry. The one
thing the image is missing is DOS itself: `mformat` lays no system tracks, so
`SYS A:` it from your DOS of choice, or copy the files onto a disk that
already boots.

`GMAIL.EXE` takes four switches, none normally needed: `/40` and `/80` force a
width (and the mode change) instead of inheriting the current one, `/MONO`
keeps the black-and-white attribute table on a colour adapter — for the LCD
and composite screens that render colour as mud — and `/SNOW` gates every
video write on the retrace for the genuine IBM CGA, the one card that snows in
80-column text. It is a switch rather than a heuristic because there is no
reliable way to detect a true CGA and every other machine would pay the wait
for a fault it does not have.

The H89 build is z88dk too, in the same container. Its fujinet-lib is the
`h89-setup-after-reset` branch, which has no release archive for `fnlib.py` to
fetch, so `make h89-fnlib` (on the host) copies a checkout — `FNLIB_H89`, by
default `~/Workspace/fujinet-lib` — into `_cache/`, and the build compiles it
there with the z88dk that links the program. `gmail.h8d` is a 100 KB H17 data
disk in Heath CP/M's format holding `GMAIL.COM`, made by `appmake` and run
through `mekkogx/hz89-dir-fixup.py`, because Heath CP/M stops its directory
search at the all-zero entries `appmake` leaves. The HDOS `gmail.h8d` holds
`GMAIL.ABS` with its overlays packed after it, and goes through
`mekkogx/hdos-dir-fixup.py`, because `appmake` writes the file's last-sector
count one short.

The ZX Spectrum build is z88dk in the same container. Its fujinet-lib target is
on fujinet-lib's main branch and in no release yet, so `make zx-fnlib` (on the
host) puts a `git archive` of `FNLIB_ZX_REV` from `FNLIB_ZX` (by default
`~/Workspace/fujinet-lib`) into `_cache/`, where the build compiles it:

```sh
make zx-fnlib
defoogi make zxspectrum    # -> r2r/zxspectrum/gmail.tap
```

`tools/zx/budget.py` checks the memory after the link (see the ZX Spectrum
notes below).

The Challenger 1P is built on the host, with cc65, by `tools/osi/build.mk`
rather than the platform rules: two programs, each with two overlays, on one
`.65d` disk. Its fujinet-lib target is on the tschak909 fork's `osic1p-dev`
branch and in no release yet, so `make osi-fnlib` puts a `git archive` of
`FNLIB_OSI_REV` from `FNLIB_OSI` (by default `~/Workspace/fujinet-lib`, which
needs that branch fetched) into `_cache/` and builds it there:

```sh
make osi-fnlib
make osic1p                # -> r2r/osic1p/gmail.65d
```

`tools/osi/ovlcheck.py` checks the overlays and the memory after each link
(see the Challenger 1P notes below).

`make apple2enh` needs `ac` and `acx` from
[AppleCommander](https://github.com/AppleCommander/AppleCommander/releases/); it
downloads and caches a ProDOS 2.4.3 image to build the disk from.

`make atari` additionally needs `dir2atr` **and** `atr` from
[jhallen/atari-tools](https://github.com/jhallen/atari-tools) — `mekkogx`'s
disk recipe requires `atr` unconditionally even though the Atari path never
uses it. If you don't have it, either use `make atari/product` or run the whole
build in the container: `defoogi make atari`.

The Atari link line carries `-Wl -D,__RESERVED_MEMORY__=2048`, which carves 2 KB
off the top of memory for a 1 KB-aligned player/missile buffer. It has to go
through `-Wl`: `cl65` forwards a bare `-D` to the *compiler*, which never runs
on a link-only invocation, so the flag would be silently dropped and no memory
would actually be reserved.

## Running

```sh
cd /path/to/fujinet-pc-atari/build/dist && ./run-fujinet &
atari800 -nobasic -netsio -run r2r/atari/gmail.com
```

On the CoCo the bus is DriveWire rather than SIO, so the far end is
fujinet-pc-**coco** and the machine needs an HDB-DOS DriveWire ROM for the
vector at `[$D93F]`:

```sh
cd /path/to/fujinet-pc-coco/build/dist && ./run-fujinet &
xroar -machine coco2bus -cart-type rsdos -cart-rom hdbdosdw3cc2 -becker \
      -load-fd0 r2r/coco/gmail.dsk
```

xroar's Becker port and fujinet-pc's BoIP port both default to 65504, so the two
find each other with no configuration.

On the Adam the bus is AdamNet, the far end is fujinet-pc-**adam**, and the
direction of the connection is the other way round from both of the above:
ADAMEm *listens* and fujinet-pc connects in, so ADAMEm goes up first.

```sh
cd /path/to/fujinet-pc-adam/build/dist && ./run-fujinet &
adamem -fujinet -tapea r2r/adam/gmail.ddp
```

Both default to port 65216 and find each other with no configuration. Note that
the ADAM boots disk before tape, so with fujinet-pc serving its own CONFIG on
disk slot 1 that is what comes up; to boot the client instead, mount
`gmail.ddp` in slot 1 from CONFIG, or drop it in as fujinet-pc's
`data/autorun.ddp`.

**Device `0x03` has to be forwarded.** The client reads the clock from the
AdamNet clock device, and ADAMEm's default `an_forward_mask` covers the printer,
the disks, the network units and the Fuji gateway but not the clock. Without
`(1UL << 0x03)` in it the read fails, `src/clock.c` gives up, and every message
is labelled in UTC — quietly, because that is exactly what a machine with no
clock is supposed to do.

On the PC the far end is fujinet-pc-**rs232** and the resident driver carries
the bus: `CONFIG.SYS` loads `FUJINET.SYS` (both already on `gmail.img`), which
owns a COM port and installs the `INT F5` vector everything in this client
talks through. `FUJI_PORT` picks the port — **the PCjr's internal UART sits at
the COM2 address, so a PCjr needs `FUJI_PORT=2`** — and `FUJI_BPS` the rate.
Under 86Box, a machine with `serialN_device = fujinet` wired to fujinet-pc's
BoIP port is the same thing with the cable emulated; note that 86Box v7 reads
`86box.cfg` all-lowercase, and silently starts a default machine if your
config is named `86Box.cfg`. The driver sets DOS's clock from the FujiNet at
load, but the client does not read the DOS clock — it asks the clock device
for the ISO form directly, because the `+HHMM` offset is what turns the wire's
UTC timestamps into a local date column.

The NES runs on the FujiNet NES cartridge, whose firmware is in
`fujinet-firmware`'s `pico/nes/` and whose far end is the ESP32's
`fujiversal-nes` build. Put `gmail.nes` where the NES CONFIG can see it and
boot it from there; the FujiNet pushes the image to the cartridge, which runs
it as an MMC3 board. With no hardware,
[FujiNet Go NES](https://github.com/FujiNetWIFI/fujinet-go-nes-desktop) is the
whole rig in one program -- MesenCE with the cartridge board and fujinet-pc
built in -- and *Open Cartridge…* runs the image in place of CONFIG. It can
also attach either Famicom keyboard.
On the H89 the far end is the FujiNet card on the 82C55 at 0D0H — or, in
[fujinet-go-h89-desktop](https://github.com/tschak909/fujinet-go-h89-desktop),
the same card emulated, with fujinet-pc-**rs232** on its BoIP port. Boot CP/M,
put `gmail.h8d` in a second drive and run `B:GMAIL`, or mount it on the
FujiNet and run it through FNDISK. It needs a 62K CP/M or larger, which is
also what FNDISK needs. Under HDOS 2.0, `MOUNT SY1:` and `RUN SY1:GMAIL.ABS`,
or with `gmail.h8d` in a FujiNet slot, `LOAD FN:`, `MOUNT FN0:` and
`RUN FN0:GMAIL.ABS`. It needs a 64K H89, and fits with FN: loaded; with LP:
loaded too it says so and goes back to the prompt.

The ZX Spectrum's far end is the FujiNet card in the expansion slot.
`gmail.tap` is a BASIC loader and the program. The card's own firmware boots
only 16K cartridges for now, so load the tape however the Spectrum loads tapes
(a real one, a DivMMC, ...), with the card in the slot. In
[FujiNet Go ZX Spectrum](https://github.com/FujiNetWIFI/fujinet-go-spectrum-desktop),
mount `gmail.tap` in CONFIG's slot 1 and boot it: the desktop loads tapes from
there itself.

The Challenger 1P's far end is the FujiNet card. Put `gmail.65d` in a host
slot, mount it in drive A from CONFIG and boot it (`ESC`): the boot track
reads CONFIG's screen setting and loads the 24x24 or the 48x12 program, in
colour if CONFIG asks for it and a 630 board is there. It needs an 8K C1P
and RAM at 2000h-7FFFh: when the card's is off, the boot track asks (`R`)
and turns it on. In
[FujiNet Go OSI](https://github.com/FujiNetWIFI/fujinet-go-osi-desktop),
import the disk to the SD and boot it from CONFIG the same way.

Gmail needs a Google grant with the `gmail.readonly` and `gmail.send` scopes,
authorized through the FujiNet Web UI — and it is per fujinet-pc instance, so
a grant authorized against the Atari build's config is not visible to the CoCo
build's. Only run one instance per bus: two of them fight over the port and
one will exit mid-session. **A grant stored before the send scope existed
never gains it**: browsing keeps working, but every send fails with 167 until
Google is re-authorized in the Web UI.

## Testing

**Host tests** cover the portable text handling — the line-ending soup, the
line-accumulator overflow, wrapping, truncation and the epoch arithmetic — and
the compose form: the exact draft bytes each mode emits (a bare-body reply is
precisely `"\n" + body`), per-mode validation, the `Fwd:` prefill, and the
forward truncation budget, which the wide shapes genuinely overflow and the
narrow ones prove is never tripped by accident.

They also cover the two things added since: the form's wrap, where every
assertion is written against `FRM_BODY_COLS` rather than a literal so that
running six shapes actually buys something, and the wall clock, where
`plat_ticks()` is a variable this file sets and a day of it therefore costs
nothing. The minute, the hour, midnight, a counter that wrapped and an absence
longer than an hour are all boundaries it is much better to assert than to
reason about. These are the fiddliest parts
of the program and they have no platform dependency, so they run natively
instead of through a cross-compile and an emulator:

```sh
make -C tests
```

Built once per screen shape, because the core's fixed widths are overridable
and every backend overrides them: `hosttest` is the Atari's shape, `hosttest80`
the Apple II's, `hosttest32` the CoCo's, `hosttestadam` the Adam's,
`hosttestdos`/`hosttestdos40` the two faces of the MS-DOS build, and
`hosttesth89` the H89's 76-column frame. That is the
only way the width-dependent paths get covered at widths the Atari never
reaches in either direction, and the assertion that earns the extra binaries is
the one that checks no produced row is wider than the wrap width — a
`BODY_STRIDE` mismatch or an off-by-one in the hard split lands there and
nowhere else.

The fourth is not a duplicate of the third, though both are 32 columns wide. The
CoCo pays for its narrow screen by dropping `IDX_MAX` to 11; the Adam has five
more rows and keeps the portable 16. So `hosttestadam` is the only shape where
the widest index meets the narrowest wrap, and the only one whose row budget is
320.

The MS-DOS pair is one backend, not two: the same binary stores 78-column rows
and picks its wrap width at boot from the video mode, through the `GM_RT_COLS`
hook in `src/gmail.h`. `hosttestdos` is that binary on an 80-column screen and
`hosttestdos40` the same storage wrapping to 38 — the only shape anywhere with
`WRAP_COLS` narrower than `BODY_COLS`, and therefore the only one that covers
the hook at all.

Adding the third shape found two latent bugs in this file rather than in the
program, both of the same kind: a test that named a width as a literal but sized
something from a `BODY_*` macro, and so had only ever been correct by accident.
`test_wrap()` wrapped to 40 columns into rows of `BODY_STRIDE`, which was 41 and
79 and is now also 33 — it had been writing out of bounds all along and had
never been handed a buffer small enough to notice. And the token-paragraph
assertion ingested a flat 200 characters as one line, which is fine while every
`LINE_CAP` is at least 200 and counts an accumulator flush as a wrap when it is
not. Both now derive their sizes from what they actually depend on.

The date tests are worth their space for one reason: 2100 is not a leap year,
and the full Gregorian rule is the only thing that makes `civil_from_days` get
it right. The two assertions a day either side of 2100-03-01 are what hold it.

What none of this can catch is a code generator getting the arithmetic wrong.
The CoCo's day of the month came out two days late while all 61 assertions
passed, because the fault was in CMOC's 8-bit multiply and not in this source —
see the note on `mp` in `src/date.c`. It was found by photographing the running
screen, which is what the capture tools below are for.

**Headless screen capture** builds, runs the client with no display, and decodes
the text screen out of the machine's memory. The Atari one breaks where the
program blocks on the keyboard and dumps all 64K, decoding the text screen, the
display list and the P/M buffer out of it:

```sh
tools/atari-shot.sh                          # fake data, first screen
tools/atari-shot.sh "K_DOWN,K_DOWN,K_ENTER"  # scripted keys, fake data
REAL=1 TMO=300 tools/atari-shot.sh           # against real Gmail
```

`tools/apple2-shot.sh` is the counterpart and takes the same arguments:

```sh
tools/apple2-shot.sh                          # fake data, first screen
tools/apple2-shot.sh "K_DOWN,K_ENTER"         # scripted keys, fake data
REAL=1 WAIT=45 tools/apple2-shot.sh           # against real Gmail
```

It drives `applen`, the ncurses frontend of the
[FujiNet fork of AppleWin](https://github.com/FujiNetWIFI/AppleWin), which is
not built by default — configure that tree with `-DBUILD_APPLEN=ON` and point
`APPLEN` at the result. It shares the emulator core with `sa2`, so the SmartPort
device relay works from it and a `REAL=1` run reaches fujinet-pc.

What gets decoded is a save state, not the terminal: `applen`'s own
`MapCharacter()` folds screen codes `$00-$1F` and `$40-$5F` onto the same
reversed glyphs, so inverse uppercase and MouseText come out identical, and
those are the two things worth telling apart. The decoder prints the text, an
inverse-video map and a MouseText map for that reason. Three things about
driving `applen` are easy to get wrong and all three are documented in
`tools/apple2-run.py`: `--state-filename` is ignored unless the file already
exists, `--headless` never creates the window that F11 is read through, and
`set_escdelay(0)` means the F11 sequence has to arrive in one write.

`tools/coco-shot.sh` is the third, same arguments again:

```sh
tools/coco-shot.sh                          # canned data, first screen
tools/coco-shot.sh "K_ENTER"                # scripted keys, canned data
REAL=1 TMO=300 tools/coco-shot.sh           # against fujinet-pc-coco
```

It drives [xroar](https://www.6809.org.uk/xroar/) with no display and reads the
512 bytes of the 32×16 page at `$0400` out of the running machine over xroar's
GDB target. That is the *entire* visual state of this backend, so `coco-decode.py`
can print four panes from it — text, inverse video, semigraphics colour, and the
screen expanded to 64×32 with every semigraphics cell broken into its four
quadrants. That last pane is drawn in exactly the form `src/coco/logo.c` comments
its byte tables in, so a capture of the mark can be compared against the source
picture character for character.

Three things about driving it are easy to get wrong, and all three are in the
script's comments: `-type` must use `\r`, because `\n` maps to the CoCo's DOWN
ARROW and types the command without entering it; xroar's `-timeout` counts
*emulated* seconds, so pairing it with `-no-ratelimit` fires it before the
machine finishes booting, and the real guard is the socket timeout in
`coco-rsp.py`; and `Z0` breakpoints are accepted, answer `OK` and never fire, so
`coco-rsp.py` interrupts and samples the PC in a loop instead.

`tools/adam-shot.sh` is the fourth, and the one that cannot work the way the
other three do. ADAMEm has no monitor and no GDB stub, so there is nothing to
break in. What it has instead is a snapshot format carrying all 16K of VRAM and
an `-autosnap` mode that writes one at shutdown, so the recipe is to run the
machine blind under SDL's dummy drivers, stop it after a fixed wall-clock time,
and decode the screen out of the state it left behind:

```sh
tools/adam-shot.sh                          # canned data, first screen
tools/adam-shot.sh "K_DOWN,K_ENTER"         # scripted keys, canned data
REAL=1 WAIT=90 tools/adam-shot.sh           # against fujinet-pc-adam
```

The capture is therefore timing-based rather than event-based, which is the one
respect in which this harness is weaker than the other three; `WAIT` is generous
by default for that reason.

`tools/msdos-shot.sh` is the fifth, and the easiest of the lot, because a DOS
program needs no debugger to give its screen up: the `GM_SHOT` hook in
`src/msdos/input.c` writes the B800 text page to `SCREEN.BIN` at the moment
the program would block on the keyboard, and the mounted host directory is
where the file lands. dosbox-x's only job is to exist, under SDL's dummy
video driver:

```sh
tools/msdos-shot.sh                          # canned data, first screen
tools/msdos-shot.sh "K_DOWN,K_DOWN,K_ENTER"  # scripted keys, canned data
MODE=40 tools/msdos-shot.sh                  # the 40-column layout
MACHINE=hercules tools/msdos-shot.sh         # the MDA path, mode 7
MACHINE=pcjr tools/msdos-shot.sh             # the PCjr's BIOS
```

`MACHINE=hercules` is the capture that earns its keep: dosbox-x's hercules
machine boots *claiming mode 3*, which is exactly the trap the equipment-word
probe in `src/msdos/screen.c` exists for, and how it got a regression test.
`tools/msdos-decode.py` prints the glyphs and an attribute pane; the 0x70
bars, the 0x0f unread rows and the 0x01 underline beneath the reader's subject
are only visible in the second.

One wart is this compiler's own: `wcc` cannot carry a comma through `-D` —
everything after it parses as a second file to compile — so the script
translates the `K_*` and `E_*` names into the code string `GM_FAKE_KEYS_STR`
(`'0' + code`, sixteen values through `'?'`) and `src/msdos/input.c` accepts
either spelling; anything `'@'` or above in the string types itself into the
compose form, which is how a capture fills in an address. Nobody types the
codes by hand.

Scripted keys drive the compose form too, on every platform: the `E_*` names
from `src/gmail.h` move the cursor (`E_ENTER` is next-field — inside the form
`K_ENTER`'s value means `E_RIGHT`, which is the one trap), and printable ASCII
codes type. So `"K_ENTER,K_REPLY"` photographs the reply form,
`"K_COMPOSE,97,64,98,E_ENTER"` a compose with `a@b` already in To, and a build
with `-DGM_FAKE_SEND_FAIL=167` (or 132, 162) makes the canned send fail so the
error screens and the return-to-form path can be photographed.

`tools/adam-decode.py` renders the result as a PNG, because on this machine a
picture is the honest output — the screen is a bitmap and the parts of the
client that only exist here are not checkable from glyphs. Two text panes come
with it: the background ink of every cell, which is what shows the app bar, the
rule row, the selection bar and the unread chips without needing to recognise a
character; and the sprite attribute table with a **per-scanline count**.

That second pane is the one worth reading. Four sprites is the hardware's limit
and this mark sits exactly on it, so anything that adds a fifth to those
scanlines silently costs the mark a stroke — and it is invisible in a screenshot
precisely because the emulator, unlike the hardware, draws all of them.

The snapshot carries all of RAM as well as all of VRAM, which makes it a
debugger of last resort: an address out of `r2r/adam/gmail.map` reads straight
out of the file at offset `2434 + 16384`. That is how the clock was confirmed to
be parsing — `_iso` held `2026-08-30T14:55:56+0000` and `_gm_year` held 2026 —
on a screen that had no date on it to look at.

That sampling is the only reason this backend has a frame wait at all. It has no
wall clock and no alarms, but a sampled PC has to land somewhere with a name on
it, so `plat_key_block()` polls `inkey()` around a tight `plat_vsync()` spin
rather than blocking in the BASIC ROM's keyboard scan.

`tools/nes-shot.sh` is the sixth. It runs the image headless in FujiNet Go NES's
own core (`libnes_session.a`, the emulator and the in-process FujiNet
together), through `tools/nes/harness.c` -- built by
`tools/nes/build-harness.sh` from the desktop app's build tree -- and like the
others it reads the program's memory rather than the picture: the text comes
from the text screen's shadow in WRAM, found by label. The bitmap has no
character codes in it to read back. What it adds is `check`, which holds the
frame the PPU actually drew to that text cell by cell -- each cell's glyph out of
the font in the ROM, every ink pixel one colour, every paper pixel another --
skipping only what a sprite covers. That is the test of the whole display
engine at once: the composer, the drain, the interrupt's band switches.

```sh
tools/nes-shot.sh inbox                            # canned data, first screen
tools/nes-shot.sh reader "K_DOWN,K_ENTER,K_RIGHT"  # scripted keys
tools/nes-shot.sh osk "K_COMPOSE" -- "pad a" "pad right" "pad a"   # the pad
tools/nes-shot.sh kbd --kbd fb -- "type c" "sleep 500" "type hi"   # a keyboard
FAIL=212 tools/nes-shot.sh err "K_COMPOSE,97,E_ENTER,98,E_SAVE"    # an error
GRANT=~/path/to/fnconfig.ini REAL=1 tools/nes-shot.sh real          # real Gmail
```

Each run writes `build/shots/NAME.txt` (the screen, with every two-row band's
palette in the margin: `P`aper, `S`election, `G`rey, `R`ed) and `NAME.png`.
Commands after `--` go to the harness once the scripted keys have run out.
`GRANT` lends the run another FujiNet's Google grant: the harness's FujiNet is
a throwaway with its own config, so it copies just the `[GoogleDrive]` section
out of the named `fnconfig.ini` into FujiNet Go NES's own. The harness
needs the BoIP port the desktop app uses, so it cannot run while the app is
open.
`tools/h89-shot.sh` is the H89's capture, in fujinet-go-h89-desktop's
`h89_headless`: it boots the 64K CP/M disk that emulator ships from one H17
drive, runs `B:GMAIL` from another, presses H19 keys by name, and writes the
screen as text and as a PNG at each `shot`. The text has no reverse video in
it, so the bars and the keycaps are checked in the PNG — `tools/h89/revmap.py`
prints which cells of one are reverse.

```sh
tools/h89-shot.sh                              # canned data, the inbox
tools/h89-shot.sh "down return shot down shot" # read, then a line down
tools/h89-shot.sh "blue type:a@b.c shot"       # the form, typed into
REAL=1 FUJINET=127.0.0.1:9995 TIMEOUT=300 tools/h89-shot.sh "wait:60000 shot"
OS=hdos TIMEOUT=300 tools/h89-shot.sh "return shot" # HDOS 2.0, SY1:GMAIL.ABS
OS=hdos STACK=1 tools/h89-shot.sh "return red"      # and how deep the stack went
tools/h89/hdos-fn0.sh                          # HDOS, FN: loaded, RUN FN0:GMAIL.ABS
```

`REAL=1` runs against a live fujinet-pc-rs232 over BoIP and without `--warp`,
because warp resumes after two seconds of card silence and a Gmail open is
far longer than that. `tools/h89/hostrun.sh` is the same program built
natively on the host with canned data, its console bytes fed through
`tools/h89/h19model.py`, a model of the H19: seconds to see a screen, and with
`RAW=1` the bytes themselves — which is how the reader's line scroll is seen
to cost one line and not nineteen.

`tools/zx-shot.sh` is the ZX Spectrum's. It builds the tape, runs it in FujiNet
Go ZX Spectrum's own core (FUSE, the card's firmware and the in-process FujiNet,
in real time) through `tools/zx/zxprobe.c` (built by `tools/zx/build.sh` from
the desktop app's `build-tests` tree), and runs a script of steps from
`tools/zx/steps/`. Each step boots the tape from CONFIG, presses keys, types, or
waits for text. The probe reads the screen by matching each cell against the
ROM font, plain and bold, taken from FUSE's `48.rom`; it also checks
attributes, takes pictures, and times how fast a key answers. Canned runs go in
`unshare -rn`, offline.

```sh
tools/zx-shot.sh tools/zx/steps/inbox.steps           # canned data, the inbox
tools/zx-shot.sh tools/zx/steps/form.steps            # typing, DELETE, caps, send
FAIL=212 tools/zx-shot.sh tools/zx/steps/fail.steps   # a send that fails
MODEL=plus3 tools/zx-shot.sh tools/zx/steps/read.steps
REAL=1 GRANT=~/path/to/fnconfig.ini tools/zx-shot.sh tools/zx/steps/live.steps
```

`build/zxspectrum/run/NAME/probe.txt` is the log, with PASS or FAIL last, and
the pictures are beside it. `GRANT` works as it does for the NES. A live run
needs the BoIP port the desktop app uses, so it cannot run while the app (or
another probe outside a namespace) is open.

`tools/osi/rig/rig.sh` is the Challenger 1P's. It runs the disk in FujiNet Go
OSI's headless runner (the emulated C1P, the card and the in-process FujiNet,
in real time; `tools/osi/rig/mkprobe.py` builds it from the desktop app's
`build-gnome` tree with steps to hold keys and read memory), boots it from
CONFIG, and runs a script of steps from `tools/osi/rig/steps/`. `PREFS` is
CONFIG's screen: 0 24x24, 1 48x12, 2 and 3 the same in colour. Canned runs go
in `unshare -rn`, offline.

```sh
make -f tools/osi/build.mk XFLAGS=-DGM_FAKE_DATA NAME=fake FNLIB_OSI=$PWD/_cache/fujinet-lib-osic1p
tools/osi/rig/rig.sh build/osirig/keys tools/osi/rig/steps/keys.steps
PREFS=3 tools/osi/rig/rig.sh build/osirig/read tools/osi/rig/steps/m2-read.steps
tools/osi/rig/matrix.sh        # every test, every layout: builds its disks
tools/osi/rig/sheets.sh        # pictures of every screen, both looks
```

`OUT/stdout.txt` is the log, with PASS or FAIL last, and the pictures are
beside it. A `-DGM_TIMING` build keeps each paint's milliseconds, the
overlays' loads and the longest stretch without a key scan for
`steps/timing.steps` to read; `-DGM_SHOW_FLAT` steps through the flat screens.
`REAL=1 GRANT=~/path/to/fnconfig.ini` runs a product disk against Google with
that FujiNet config's grant; it needs the BoIP port the desktop app uses.

`-DGM_FAKE_DATA` replaces both fetches with generators that deliberately hit
the awkward cases — an empty display name, fields straddling every column
budget, runs of non-ASCII, a control byte, a token too long to wrap, mixed line
terminators, and enough text to overrun the row cap. It needs no FujiNet, no
network and no Google account.

---

## Atari implementation notes

**Colour.** GRAPHICS 0 gives one background and one text luminance per frame,
so two display list interrupts split the screen into three bands: a light
header, a white message area, and a Gmail-red footer. We do not build a display
list — the OS already has a correctly aligned one whose LMS points at the
screen memory conio writes to, so `src/atari/dli.c` just sets the interrupt bit
on two of its mode bytes and can put them back exactly.

Worth knowing before changing any colour: **in ANTIC mode 2 a character's
pixels take their hue from `COLPF2` and only their luminance from `COLPF1`**.
Text is never a different colour from its band, just a different brightness.
All the real colour on screen comes from the logo, which has its own four
registers.

**The logo** is four players, one per stroke of the "M", positioned by
independent `HPOS` so the strokes touch rather than tiling on an eight-bit
grid. Double width makes it 44 colour clocks — eleven character cells — wide.
Priority runs lowest player first, so the red and yellow diagonals cross over
the pillars where they meet, which is the fold in the real mark.

**Text output** goes straight into screen memory rather than through conio.
`cputc()` wraps at column 40 and scrolls the whole screen when it runs off row
23, which would wreck a full-width footer. For the same reason the keyboard is
read by calling `KEYBDV` directly (`src/atari/key.s`): cc65's `cgetc()` calls
`setcursor()`, which writes a stale character back over the previous cursor
cell and clears the inverse-video bit on the current one.

**`KEYBDV` blocks, so the waits poll around it.** The wall clock has to advance
and repaint while a screen sits waiting, and nothing does either from inside the
firmware read. `CH` (`$02FC`) is where the keyboard IRQ leaves the raw code, so
"nothing pending" costs one load and the wait runs a frame at a time through
`plat_vsync()` and `clock_pump()`. `plat_ticks()` reads `RTCLOK`, which the OS
vertical blank keeps advancing through an SIO transfer as well — the one bus
here whose clock does not lose the length of a fetch.

A headless build is the exception and blocks in the real read. That is where
`tools/atari-shot.sh` sets its breakpoint: once the scripted keys are spent the
program has to come to rest somewhere the monitor can catch it, and a polling
loop would spin until the capture timed out with nothing to show.

**SIO.** Every network and fuji call is bracketed by `plat_net_begin()` /
`plat_net_end()`, which suppress display list interrupts for the duration —
SIO runs with interrupts disabled and is timing critical. Nothing is lost
visually, because the screens that are up during a transfer are flat by design.

**Status bytes.** Success is reported as **0** in `DVSTAT+3` over SIO. The
Intellivision version treated 1 as the only success value and fujinet-lib's own
header says the same ("1 for normal OK status, don't ask why"); neither is true
here. `st_ok()` in `src/net.c` accepts both — every value that actually means
something (136 EOF, 167, 170, 210, 212) is distinct from either.

**Memory** (48K/64K machine, `cfg/atari.cfg`):

```
$2000-$A995   program: code, rodata, data, bss
    ...       650 bytes spare
$AC20-$B41F   C stack, growing down from $B41F
$B420-$BC1F   reserved by __RESERVED_MEMORY__
$B800-$BBFF     player/missile buffer, 1K aligned, PMBASE = $B8
$BC20-$BC3F   OS display list      (borrowed, interrupt bits only)
$BC40-$BFFF   OS screen memory     (written directly)
```

Check `__BSS_RUN__ + __BSS_SIZE__` against `$AC20` in `r2r/atari/gmail.map`
before raising `BODY_ROWS`, and check the `-DGM_FAKE_DATA` build as well as the
product — the canned wire data links alongside the real transport, so the two
are within a few dozen bytes of each other here and either can be the one that
runs out.

This is the machine with the least room, and `BODY_ROWS` is where it comes
from. 300 → 224 is what pays for a compose form that holds four windows
(`FRM_NBODY` 12 → 48, 1,404 bytes) plus the wrap, the scroll and the wall
clock. The reader keeps 224 × 40 = 8,960 characters, twelve screens of a very
long message, which was never the thing anybody complained about.

---

## Apple II implementation notes

**One bit per pixel, so the extra forty columns carry the date.** The Atari
spends its colour on a player/missile logo and has none left for anything else;
80-column text has no colour at all. What replaces it is not a graphical trick
but a column. The wire has always sent an 8-byte timestamp that a 40-column
listing has to throw away — `From` and `Subject` already truncate hard — and at
80 there is room to render it. It is the column every mail client leads with,
and it is also the only thing that makes the local read/unread mark legible,
because that mark is a comparison against exactly this value. `src/date.c` and
`src/clock.c` are new and portable; the Atari now shows the same date on the
free half of its page-indicator row.

**No POSIX timezone parser.** `clock_get_time(buf, TZ_ISO_STRING)` hands back
`YYYY-MM-DDTHH:MM:SS+HHMM` already resolved through the FujiNet's `[General]`
timezone, so the trailing `+HHMM` *is* the offset, DST included. Reading it once
at boot is the whole of the timezone story. `clock_get_tz()` would give the rule
(`CST6CDT`) instead of the answer, which is more work for less. The buffer is 26
bytes and validated before it is trusted: the library's copy loop compares only
the low byte of a two-byte count, so a count of 0 or 256 stores 256 bytes.

**The unread marker moved out of the selection bar.** On the Atari it sits in
column 1, inside the bar. Here it is a MouseText diamond in column 0 with the
bar starting at column 1, because MouseText occupies the very character codes
the inverse forms would have used — there is no inverse of a glyph. A diamond
inside the bar would fall back to ASCII and change shape on the one row the
cursor is on.

**The app bar is inverse and the hint bar deliberately is not.** Same reason.
Row 23 is the row with the arrows on it, and an inverse hint bar would have to
spell them `^v<>`. Drawing hints on ordinary background is also what every Apple
II program that uses MouseText does.

**MouseText travels in the control range.** `copy_san()` clamps every index
field to `$20-$7E` and `body.c` applies the same rule byte by byte to message
text, so bytes `$01-$1F` can only come from a string literal in
`src/apple2enh/`. The blitter reads one as MouseText glyph `$40 + byte`, which
lets hint strings carry arrows as ordinary C literals. Spell them as octal
escapes: `"\x1B"` followed by a hex digit is one escape, not two characters.

**Text goes straight into the two text pages.** Even columns live in auxiliary
memory and odd in main, so a run of text is two interleaved runs in two banks.
`screen.c` composes a whole field and `blit.s` writes the odd half and then the
even half, so a field costs one bank switch rather than one per character. The
technique is cc65's own (`libsrc/apple2/cputc.s`): with 80STORE on, a touch of
`HISCR` pages `$0400-$07FF` to aux. Interrupts are held off across the aux
window, because the low-memory vectors a handler expects are not there while it
is open. It is `blit.s` and not `screen.s` because the build globs `*.c` and
`*.s` from one directory onto `<name>.o` — the same reason `src/atari/` splits
`dli.c` from `dlihw.s`.

**Nothing brackets the device calls.** `plat_net_begin()` and `plat_net_end()`
are empty. The Atari uses them to suppress display list interrupts, because SIO
runs with interrupts disabled and is timing critical; there is no interrupt
handler, frame counter or sound here to suppress, and SmartPort is a subroutine
call into card firmware. The `timer.c` here is not a suppressor but a counter:
this machine has no free-running tick of its own, so `plat_vsync()` keeps one,
and the key waits poll around it rather than spinning on the keyboard alone.
The cost is that the count stops during a SmartPort transfer, which the
half-hour resync absorbs.

**`fn_default_timeout` does nothing on this bus, and the error path had to learn
that.** The only reader in fujinet-lib is the Atari bus layer, where it becomes
`DTIMLO`. SmartPort has no host-side timeout at all. Worse, `open_error()` used
to test `fn_device_error == 144`, an SIO status that is not even in SmartPort's
value space — so every failed open reported as a timeout, including the 212 that
means "authorize Google in the Web UI", which is the one error a first-time user
is guaranteed to hit. `src/net.c` now asks the device once, under
`#ifdef __APPLE2__`.

**Line endings differ per bus, and the ingest was already immune.** `Protocol.h`
defaults `native_eol` to CR and only the SIO network device overrides it to
`$9B`, so a body arriving over SmartPort really is CR-terminated. `src/body.c`
has always accepted `$9B`, CR, LF and CRLF. Do not "simplify" it — this is the
bug that cost the sibling calendar client an entirely empty screen.

**`__HIMEM__` goes to `$BF00`.** `apple2enh.cfg` presumes RAM ends at `$9600`,
leaving room for ProDOS file buffers this client never opens — fujinet-lib talks
SmartPort directly and nothing here touches the filesystem. `$BF00` is the
ProDOS global page, the real ceiling.

**Memory** — check `r2r/apple2enh/gmail.map`; `ld65` reports an overflow of
the `BSS` area as a warning followed by a hard link error, so the ceiling is
not something you have to work out by hand.

`gm_body` is the largest object in the program. `BODY_ROWS` comes *down* from
the Atari's even though the buffer grows, because at 78 columns a message needs
about half the rows: 176 × 78 holds 13,728 characters against the Atari's
8,960. It has come down twice. First 240 → 232, when the compose form arrived
and the ~1.35K `frmbuf` overflowed BSS by 346 bytes. Then 232 → 176, when the
form learned to hold four windows instead of one: `FRM_NBODY` 14 → 42 is 2,156
bytes at 77 bytes a line, and the wrap, the scroll and the wall clock are most
of another 800. Check the map before raising anything, and mind that
`__STACKSIZE__` trades directly against BSS.

---

## CoCo implementation notes

**Semigraphics is per byte, so this is the one backend that draws the mark.**
The 6847 decides from bit 7 whether a cell is a character or a 2×2 block of
colour, with no mode switch and no second display list: `$00-$3F` is a glyph
with INV asserted, `$40-$7F` the same glyph normal, `$80-$FF` a colour and a
quadrant mask. Gmail's four brand colours land on four of the eight the VDG has
and the envelope lands on buff, so the mark is a white envelope with four
coloured strokes on it — as ordinary bytes in screen RAM. The Atari needs four
players steered by an interrupt to get the same colours up; the Apple, at one
bit per pixel, can only make the envelope an inverse block and leave the strokes
as holes in it.

**Every colour boundary falls on a cell edge.** All four quadrants of a cell
share one colour, so the strokes are a whole cell — 8 pixels — wide and step in
whole cells. A partial quadrant mask would not soften that, it would make it
worse: the unlit quadrants of a red cell are *black*, not envelope. So every
cell of the mark is `Q_ALL` and the diagonal is a clean staircase rather than a
ragged one.

**A solid green cell is invisible, and green is one of the four.** An unlit SG4
quadrant is black and the text background is green, so the mark needs black
wherever it would otherwise meet the background — a gutter cell to the right of
the header mark, and a full one-cell frame around the large one, which also
gives it an edge on the flat screens where it is the only thing on the top half
of the display. The one place this cannot be fixed is the header mark's *bottom*
edge, which meets the first list row; three sides bounded is enough to read.

**The unread column is a real coloured chip.** The Atari's marker is an asterisk
because a 40-column row has no spare column, and the Apple's is a MouseText
diamond; here it is a solid Gmail-red cell for unread and black for read. It
also has to stay outside the selection bar, because inverse video is XOR `$40`
and on a byte `≥ $80` bit 6 is part of the colour field — an inverted red chip
comes out cyan rather than highlighted. The Atari keeps its column 0 out because
an inverse space is COLPF1 and covers the player, the Apple because MouseText
has no inverse form. Three machines, three unrelated reasons, one rule.

**The blank byte is `$60`, and there is no lowercase.** `memset(scr, 0, ...)`
paints a screen of inverse `@`. And the ROM has sixty-four glyphs, uppercase
only, so `sc()` folds case and every literal in `src/coco/` is written in
capitals. Two of those sixty-four are worth knowing: `$5E` (`^`) is an up arrow
and `$5F` (`_`) a left arrow, which is why the reader's scroll hint is `^V:LINE`
— there is no down arrow to pair with the up one.

**The page size is the list height.** No backend scrolls a window inside a page:
`ui_inbox()` paints `gm_count` rows and that is the list. Sixteen rows pay for a
two-row header, eleven list rows, a two-row panel and a footer, so `IDX_MAX`
comes down to 11 and `?range=` asks the adapter for eleven. `LIST_ROWS` used to
sit in `gmail.h` as a second name for the same number and was referenced by
nothing at all; it is gone rather than left to drift.

**The panel earns more here than anywhere.** From truncates at twelve columns
and Subject at seventeen, so the two rows under the list — sixty-four cells of
`name: subject` through the shared `wrap_text()` — are what make a row readable.
The Atari has the same panel with thirty columns of list to fall back on.

**CMOC computes `a * b` in eight bits when both operands fit in a byte.** This
is not what C says: both promote to `int` first. `153 * mp` in `civil_from_days`
reached 765, came back as 253, and put the day of the month two days late — in a
way `num2()`'s own `% 10` then hid, because 131 renders as "31". Every host
assertion passed. Widening `mp` to `int` puts one operand out of byte range and
the multiply back into sixteen bits. The rule to check any new arithmetic
against: **if both sides fit in a byte and the product does not, it needs
widening.** Nothing else in the tree was exposed — `5 * doy`, `365UL * yoe` and
`wrap.c`'s `row * stride` all have a wider operand already, and this backend
casts `row` to `unsigned int` before scaling it by `SCR_COLS`.

**The 6809 is big-endian, which found a real bug in shared code.**
`struct wire_rec` was read straight off the wire with `uint32_t msgnum`, and the
comment in `gmail.h` blessed it because "the wire is little-endian and so is the
6502". Every message number and the whole folder size came back byte-swapped
here. The numbers go straight back out in a URL, so nothing would have *looked*
wrong — every open would simply have 404'd. The field is now `uint8_t[4]` and
`rd32le()` in `net.c` is the only thing that knows the wire's byte order, the
same way `date.c` already was for the eight-byte timestamp. Two little-endian
backends had been running on that assumption for the whole life of the program.

**CMOC ships no `<string.h>`, `<stdlib.h>` or `<stdint.h>`.** Everything is in
`<cmoc.h>`, which it includes for every translation unit anyway, so
`src/coco/include/` holds three shims and the portable half goes on including
them the way ordinary C89 does. The `<stdint.h>` one must *defer* to `<coco.h>`
rather than define the types itself: spelled as typedefs it collides with
`coco.h`'s, and spelled as `#define`s it turns `coco.h`'s own block into
`typedef unsigned char unsigned char;` for any file that reaches the shim first.

**`clock_get_time()` exists on this bus, and `clock_get_tz()` does not.**
fujinet-lib declares the latter for every platform and builds it for some; the
CoCo archive holds `fn_clock/clock_get_time.o` and nothing else. This client only
ever wanted `TZ_ISO_STRING`, whose trailing `+HHMM` *is* the resolved offset, so
it needs no flag for that — where the sibling calendar client, which wanted the
POSIX rule for its settings screen, needed `GC_NO_CLOCK_TZ`.

**The program is linked at `$1000`, not `$0E00`.** With Disk BASIC present a
BASIC program lives at `$0E00`, so `LOADM` into `$0E00` destroys the line that is
running it. fujinet-news and fujinet-config pay for that address with a
second-stage loader that pokes BASIC's direct-mode buffer and jumps into RUNM;
that trick is ROM-sensitive and gives `?UL ERROR` on stock Disk BASIC 1.1.
Giving BASIC 512 bytes is a cheaper price. `--limit` is what turns "silently
corrupts the stack" into a build failure, and `plat_shutdown()` cold-starts
rather than returning, because there is nothing left to return to.

**Memory** (`r2r/coco/gmail.map`, `Section: program_end`):

```
$1000-$53E0   program: code, rodata, data           (17,377 bytes)
$53E1-$7416   bss, of which gm_body is 6,864         (8,246 bytes)
$7417         program_end                    (2,025 bytes spare)
$7C00         --limit -- exceeding it is a link error, not a mystery
$7F00         --initial-s, the C stack growing down
```

The build that bounds `BODY_ROWS` is not the shipped one. A `-DGM_FAKE_DATA`
build links the canned wire data *alongside* the real transport and ends about
1.5K higher, so it is the one that runs out first — at 320 rows it had 641 bytes
left, which would have meant the next string added to a screen breaking
`tools/coco-shot.sh` while the product still fitted. Check both.

The compose form is why `BODY_ROWS` sits at 142 now, down from the 288 the
reader-only client shipped with. The form engine, the send path and their
screens took it to 208 first — ~2.6K of 6809 code, and the harness build
overflowed by 521 bytes at 240 rows. Wrapping, a body four windows deep and the
wall clock took the rest: `FRM_NBODY` 6 → 24 is 594 bytes on its own, the new
code about as much again, and 142 rows leaves the harness 634. That is still
about eleven pages of a message on a twelve-row screen, and the reader was
never the thing anybody complained about. The Makefile carries the ladder down
from here.

---

## Adam implementation notes

**This is the first backend that does not have to approximate the brand.**
GRAPHICS II is a 256x192 bitmap whose foreground and background are settable per
8x1 strip out of fifteen inks, and z88dk lays the name table out linearly so all
768 cells own their own eight pattern bytes and their own eight colour bytes. So
the app bar is a real red band, the unread column is a real red chip, and the
selection bar is a real gray highlight. The Atari has one background and one
text luminance per band, the CoCo has eight semigraphics colours and no text
colour at all, and the Apple has none.

Medium red is `#D56F5D` against Gmail's `#EA4335`. Dark red is too brown and
light red is pink, so the middle of the three is both the closest hue and the
only one white text reads against.

**The SmartKeys pay for a row, and the row buys back the Atari's page size.**
Rows 21-23 belong to smartkeyslib, which leaves twenty-one — but every other
backend spends its bottom row on a hint bar, because it has nowhere else to say
what the keys do. This machine has six labelled keys with their captions drawn
on the screen, so that row was never spent. Sixteen list rows fit, which is the
portable `IDX_MAX` and the Atari's number, on a screen eight columns narrower;
the CoCo has to come down to eleven.

`MSG_ROWS` is the one width that does come down, by exactly one. The reader
spends a row on the rule between the subject and the body, which is where the
page indicator lives now that there is no footer to put it in.

**The mark is four hardware sprites, and four is the ceiling.** A TMS9918A shows
at most four sprites on any scanline and silently drops the fifth, and a sprite
occupies every line its 16-pixel box covers whether or not its colour is
transparent. The four strokes of the "M" — a blue pillar, a red diagonal
descending right, a yellow diagonal descending left to meet it, and a green
pillar, which is the assignment `intv/gfx.bas` established and every backend
since has kept — are stacked on one spot, so they cover the same sixteen lines
and sit exactly on the limit.

Because they do, **the mark can never be wider than one sprite.** Stacking is
what makes it multicolour and stacking is what caps its width, so the white
envelope around the strokes is painted into the attribute plane rather than
drawn in a fifth sprite. That costs no sprite and no scanline, and it is the
same picture the CoCo draws in semigraphics bytes.

The two sizes are one pattern set. `logo_small()` runs the sprites unmagnified
at 16x16 — two cells square, which is what lets the app bar carry the mark
without spending a row on it — and `logo_large()` sets the VDP's global MAG bit
and gets 32x32 out of the same thirty-two bytes per stroke. The bit is global,
but the two are never on screen together: the flat screens have no app bar and
the app bar has no flat screen.

Which makes ending the sprite list load-bearing. `vdp_set_mode(2)` clears VRAM,
so slots 4 to 31 read `y=0` and sit across scanlines 1 to 16; unterminated,
twenty-eight invisible sprites push the mark off its own budget and it loses
whichever stroke the hardware gets to last. `logo_init()` writes `y=208` into
slot 4 once, and `logo_hide()` writes it into slot 0. `scr_clear()` does not
touch sprites — they live outside the character planes — so `ui_message()` has
to hide the mark explicitly or the large one from `ui_busy()` sits over the
letter.

**fujinet-lib has no clock for this bus at all.** Not `clock_get_time`, which
the CoCo does have, and not `clock_get_tz`, which it does not — `adam/src/` has
`fn_network/` and `fn_fuji/` and no `fn_clock/`.

The firmware does answer it. `lib/device/adamnet/adamClock.cpp` registers
`platformClock` at `FUJI_DEVICEID::CLOCK`, which on AdamNet is device `0x03`,
and `fujiClock` dispatches `APETIME_GET_ISO_LOCAL` (`0x49`, `'I'`) to
`send_string(get_current_time_iso(...))` — which appends a NUL, so what comes
back is `YYYY-MM-DDTHH:MM:SS+HHMM\0`, resolved through the FujiNet's
`[General]` timezone. That is exactly the buffer `src/clock.c` already parses,
so `src/adam/clock_adam.c` is a twenty-five byte read and the portable half
needs no `#ifdef`.

The sibling calendar client asks the *Fuji* device for `FUJI_GET_TIME` (`0xD2`)
instead, because `SIMPLE_BINARY` is all its `src/clock.c` wants. That form is
local wall-clock with no offset in it, which is no use here: this client needs
the trailing `+HHMM` to turn the wire's UTC epoch seconds into a date column,
and there is nothing to difference it against.

**fujinet-lib's Adam `fuji_*` calls return their booleans inverted, and this one
is on the critical path.** Thirty-seven of the `bool`-returning entry points in
`adam/src/fn_fuji/` return `fujiError_t` codes — so `FN_ERR_OK`, which is zero,
comes back as `false` and `FN_ERR_IO_ERROR` as `true`. The backend was written
to the `uint8_t` convention the `network_*` half uses and then declared with the
`fuji_*` half's.

`main.c`'s `have_fujinet()` probes with `fuji_get_adapter_config_extended()`
precisely because it is something only a real adapter can answer, so the symptom
is a FujiNet that is present, answering, and logging `Fuji cmd: GET ADAPTER
CONFIG EXTENDED` while the client insists it is not there.
`src/adam/fuji_adam.c` defines a corrected version, which leaves the library
member unreferenced so the linker never pulls it — the same trick
`clock_adam.c` uses for a function the archive does not carry at all. Delete it
once upstream returns real booleans. `fuji_read_appkey()`,
`fuji_write_appkey()` and `fuji_set_appkey_details()`, which `src/hwm.c` needs,
are among the correct ones.

**With no FujiNet answering, the client sits on the splash screen.** It looks as
though the cause is fujinet-lib wrapping each call in `while (1) { if (err ==
ADAMNET_TIMEOUT) continue; }`, but that loop is unreachable. eoslib spins one
level further down: `eos_write_character_device()` restarts itself internally
until the device settles and only ever returns a settled status, so
`ADAMNET_TIMEOUT` never reaches any caller on this bus. `ui_notfound()` is
therefore unreachable without a presence check that does not go through
`eos_write_character_device()` at all — which belongs in eoslib or fujinet-lib,
not here. Every Adam FujiNet client shares this.

**Colour and glyphs are written by different means, and every field repaints
both.** Glyphs go through z88dk's console, which knows how to blit a font cell
into eight pattern bytes anywhere; colour is `vdp_vfill` straight into the
attribute plane, one call per run. The console keeps its own notion of the
current colour and changes it whenever anything else prints — and
`smartkeys_display()` sets it six times — so a field whose colour came from
whatever `vdp_color()` was last called with is a field whose colour is a
function of paint order. Repainting the run makes each field depend on its own
arguments and nothing else.

**Nothing paints below row 20.** `scr_clear()` clears twenty-one rows rather
than calling `clrscr()`, which would take the SmartKeys legend with it and mean
asking smartkeyslib to paint it again. `sk_bind()` likewise suppresses the
repaint when the legend has not actually changed, which is what keeps a
`smartkeys_display()` — it clears and redraws all three rows — off every
`ui_inbox_sel()`.

**SmartKey labels are not clipped.** The six slots are 48, 40, 40, 40, 40 and 48
pixels wide, the font is proportional, and an overlong label is drawn straight
over its neighbour's slot. Every label here has been measured against
`smartkeys_font[]`; `Refresh` is the widest at 32 of its 40 pixels. Slot V is
left NULL on every screen, which paints it as yellow status rather than a
keycap and marks the two halves of the band — move and page on the left, act and
leave on the right.

**Column 0 stays out of the selection bar, for a fourth unrelated reason.** Here
it is that the chip's attribute byte *is* Gmail red and the bar's is gray, so a
chip inside the bar would stop being the brand colour. The Atari keeps its
column 0 out because an inverse space is COLPF1 and covers the player, the Apple
because MouseText has no inverse form, the CoCo because XOR `$40` on a
semigraphics byte recolours it.

**`plat_vsync()` is a `HALT`.** The VDP raises an NMI once per frame and z88dk's
coleco crt installs a handler for it unconditionally, so a HALT wakes once per
frame with no interrupt of our own to install and no multi-byte counter to read
twice — which is what the calendar client needs only because its HAL exposes a
tick count. It also keeps the key poll off the AdamNet bus between frames, which
a bare spin on `eos_end_read_keyboard()` would not.

**A read on this bus is a whole packet, whatever you asked for.** Every other
backend can say "give me 220 bytes" and get 220 bytes; AdamNet has no length in
a channel read at all. The client sends RECEIVE and then CLR, and the device
streams one packet -- `min(1024, bytes waiting)` -- decided entirely at its end.
fujinet-lib's `network_read_adam()` then copies that whole packet into the
caller's buffer, while the `network_read()` around it advances its cursor by
what was *requested*. So a short read does two things at once: it writes past
the end of the buffer, and it drops the surplus from the stream.

The listing is 220-byte records, and reading one per call is what every other
bus wants. Here that read consumed 1,024 bytes of the listing to use 220 of
them, so record 0 was right, records 1 and 3 were slices taken from arbitrary
offsets -- one of them landed exactly on record 13's timestamp and rendered it
as a message number -- record 2 fell in NUL padding and came out blank, and the
listing ended after four rows of a sixteen-row page. The overrun ran 804 bytes
past a 220-byte struct, through `rxbuf`, `st_bw` and the panel's wrap buffers.

`GM_PKT` in `src/net.c` is the fix and the documentation: set to 1,024 here and
0 everywhere else, it makes the index stage whole packets in a buffer of
`GM_PKT + REC_STRIDE` and slice records out, carrying the tail that straddles.
`GM_RXBUF` rises to 1,024 for the same reason -- a body read has to take a whole
packet too -- and `net.c` refuses to compile if it is smaller than `GM_PKT`.
Where `GM_PKT` is 0 the staging buffer is one record and the tail is always
empty, so the other three backends read exactly as they did before.

**`plat_shutdown()` hands the machine back to SmartWriter.** This build is
linked at `$0000` in all-RAM mode, so the boot block that loaded it is long
gone and there is nothing to return to.

**Memory** (`r2r/adam/gmail.map`):

```
$00AD-$58A9   code                                   (22,524 bytes)
$58A9-$64A7   rodata                                 ( 3,070 bytes)
$64A7-$6F47   data                                   ( 2,720 bytes)
$6F47-$AE2D   bss, of which gm_body is 10,560        (16,102 bytes)
    ...       6,611 bytes spare
$C800-$C82B   the 43-byte boot block -- the ceiling
$D390         the stack, growing down
```

Fifty-one kilobytes of address space against the CoCo's twenty-seven, which is
why `LINE_CAP` stays at the portable default, `GM_RXBUF` goes *up* to 1,024 (see
the packet note above) and `BODY_ROWS` goes up to 320 rather than down. Check
`__BSS_END_tail` against `$C800` before raising any of them, and check the
`-DGM_FAKE_DATA` build too: it links the canned wire data alongside the real
transport and ends 1,681 bytes higher, so it is the one that runs out first. At
320 rows the product build has 11,419 bytes spare and the capture harness
9,738.

---

## MS-DOS implementation notes

Open Watcom (`wcc`) targeting the 8086 in the small model, which is what "runs
on all PCs" means in practice: nothing newer than an 8088 instruction, nothing
fancier than the text page every adapter in the family exposes, one 64 KB
group for all data. The build runs in the defoogi container, links upstream
fujinet-lib's msdos archive, and talks to the resident `FUJINET.SYS` driver
through software interrupt `F5h` — there is no serial code anywhere in this
program.

**The runtime width is the one genuinely new problem.** Every other backend
knows its screen shape at compile time; a PC inherits whatever video mode it
was started in. The screen layer probes the mode once in `plat_init()` — 40
columns for modes 0/1, 80 for 2/3 and the MDA's 7 — and everything follows
from that: `ui.c` keeps one set of painters and selects the Atari's or the
Apple's column layout from a table, and the body wrap follows through
`GM_RT_COLS`, a two-line hook in `src/gmail.h` that turns the wrap width
`body.c` passes into a variable while `BODY_COLS` goes on sizing the storage
for the widest case. Wrapping 38 columns into 79-byte rows wastes half of
each row at 40 columns, and that is the entire price of one binary that runs
everywhere; the reverse mismatch is the buffer overrun the `BODY_STRIDE`
comment in `gmail.h` has always warned about, which is why the stride stays
derived and only the width gets a runtime form.

**The adapter, not the mode, decides where the text page is.** Bits 4-5 of
the BIOS equipment word are `11` for a monochrome adapter, and that is the
authoritative test for `B000` versus `B800` — an MDA or Hercules machine is
not necessarily *in* mode 7 when the program starts. dosbox-x's hercules
machine boots claiming mode 3, and the first draft of the probe trusted the
mode and wrote four thousand bytes into an address no hardware was decoding.
`plat_init()` now checks the equipment word first and normalises a monochrome
machine to mode 7, which is also how the probe got a regression test
(`MACHINE=hercules tools/msdos-shot.sh`).

**Attribute roles instead of an `inv` flag.** The other backends' screen
layers take one bit of emphasis; this hardware has attributes worth naming, so
painters pass a role — `A_TEXT`, `A_EMPH`, `A_SEL`, `A_BAR`, `A_FOOT`,
`A_UNDER` — and `screen.c` resolves it through one of three tables picked at
init: colour (the EDIT.EXE-family look, hint bar pulled to Gmail red),
black-and-white (modes 0/2, or `/MONO`), and the MDA's, where `A_UNDER` is a
real underline. One improvement falls out for free: unread emphasis and the
selection bar are independent attributes, so an unread row keeps its mark
while selected — something no existing backend could afford. The unread mark
itself is CP437's `◆`, and there is no `sc()` charset mapping at all: the
byte in the string is the glyph in the cell, and since `copy_san()` clamps
every wire field to `$20`-`$7E`, the control and high ranges belong to the
chrome.

**Cells are written straight into video memory,** not through the BIOS — INT
10h costs two interrupts per cell and this program repaints whole screens on
every page turn, which is visible at 4.77 MHz. The one machine direct writes
upset is the genuine IBM CGA, which snows in 80-column text; `/SNOW` gates
every write on the start of a horizontal retrace for that card, and it is a
switch rather than a heuristic because a true CGA cannot be reliably
detected, snow is cosmetic, and the PCjr, the MDA and virtually every clone
would otherwise pay the wait for a fault they do not have.

**Five fujinet-lib symbols are overridden app-side,** the `src/adam/`
pattern — defining the symbol leaves the library's member unreferenced, and
each file says when it can be deleted:

- `clock_get_time()` (`clock_msdos.c`) — the msdos archive has no `fn_clock`
  at all, so without this the link fails. Device `0x45`, command `'I'`
  (`APETIME_GET_ISO_LOCAL`), twenty-five bytes of
  `YYYY-MM-DDTHH:MM:SS+HHMM\0` — the same command the Adam shim sends, and
  the reason the DOS clock is *not* used instead: `FUJITIME` sets DOS time
  from the FujiNet, so INT 21h would hand back the same wall clock with the
  `+HHMM` stripped, and the offset is the entire point.
- `fuji_get_adapter_config_extended()` (`fuji_msdos.c`) — checks the INT F5
  vector before the first bus call, because without `FUJINET.SYS` the vector
  is null and `int86x` through it jumps to `0000:0000`. A missing driver
  becomes the "FujiNet not found" screen naming `CONFIG.SYS`, instead of a
  crash. Unlike the Adam's, the library's bool here is not inverted; this
  override exists purely for the guard.
- `network_open()`, `network_read()` and `network_write()` (`net_msdos.c`) —
  the current `FUJINET.SYS` speaks the FujiBusPacket protocol, in which `DH`
  is a field descriptor telling the driver how the aux bytes become typed
  parameters — and fujinet-lib 4.11.2's bus entries always send `DH=0`, no
  parameters at all. Commands that need none (status, close, the fuji and
  clock devices) work by luck; the ones that carry them do not — the firmware
  logs `Insufficient open paramaters: 0` and NAKs, which is how the first live
  run against fujinet-pc-rs232 found it. The overrides carry their own bus
  entry with `DH` set properly: `DH=2` (mode and trans as two u8 params) for
  the open, `DH=5` (the length as one u16) for the read and for the write the
  compose draft goes out through. The open also sends the devicespec at its
  real length rather than the library's flat 256 — the firmware takes the
  payload into a `std::string` verbatim — and the read replaces a
  `__WATCOMC__` branch that passed the unit *number* where a devicespec
  *pointer* was expected and bailed between chunks whenever the status error
  byte was not exactly 1, zero-as-healthy being precisely the Mailbox quirk
  `st_ok()` in `net.c` exists for.
- `network_error()` (`net_msdos.c`) — the library's version returns
  `network_status()`'s own return instead of the error byte it carried, and
  `network_open()` returns `network_error()` on a failed open — so a refused
  open reported *success*, and the 212 authorize-in-the-Web-UI error, the one
  a first-time user is guaranteed to hit, could never name itself.

`open_error()` in `net.c` gained `__MSDOS__` alongside `__APPLE2__`: the INT
F5 bus layer never writes `fn_network_error`, so recovering the protocol's
own code after a failed open takes the same single status query SmartPort
needs.

**The DGROUP budget** is the number to watch, not address space: the small
model puts every static and the stack in one 64 KB group. `gm_body` at
400 × 79 = 31,600 bytes is the largest thing in it and the whole group sits
near 42 KB — `OPTION map` is on the link line, and the Makefile comment above
`CFLAGS_EXTRA_MSDOS` carries the arithmetic. 400 rows is deliberately more
than the Apple's 240: at 40 columns the same message needs about twice the
rows it does at 78, and one binary has to be ready for either width.
`GM_RXBUF` goes to 1 K because every `network_read` is a whole INT F5/RS-232
round trip.

## NES implementation notes

cc65, MMC3 (mapper 4), on the FujiNet NES cartridge: 128K of PRG in sixteen 8K
banks, **128K of CHR-RAM**, 8K of WRAM at `$6000`. fujinet-lib is
fujinet-lib-experimental's `add-nes` target, whose bus is the cartridge's
mailbox at `$5000-$5FFF`. Its two rules shape the code everywhere: nothing ever
does a read-modify-write of `$5500-$57FF` (`checkrom.py` enforces it), and the
image carries `"FUJI"` at `$FFF0`, or the cartridge shuts the mailbox down once
it boots. Neither interrupt handler touches the mailbox, so a transaction in
flight -- `fn_commit()` busy-waits up to twelve seconds -- survives any number
of frames, and the busy dots keep bobbing through it.

**The screen is a bitmap.** Sixty-four columns of the Tom Thumb 3 x 5 font
(`assets/nes/font4x8.txt`) in 4 x 8 cells is 32 tiles a row and 896 on the
screen, against a pattern table's 256. So every cell of name table rows 2-29 is
a tile of its own that never changes, only its pixels do, and MMC3's scanline
counter switches the background's table every eight text rows -- at lines 7,
71, 135 and 199 -- with a vertical scroll of 8 so the text sits in the NTSC
safe area. A switch lands a few dozen cycles into its band's first line, which
is harmless only because that line is row 0 of a text row and blank in every
glyph: `mkgfx.py` refuses a glyph that draws there.

Plane 1 of every bitmap tile is `$FF` and only plane 0 is drawn, so a pixel is
paper or ink and **all colour comes from the attribute table**, four columns by
two rows at a time. Every layout is built on that: a message in the list is two
rows because a highlight is, the four palettes are page (white and black),
selection (Gmail's pale blue), read mail and quiet text (grey ink) and the app
bars (Gmail red), and anything in more than two colours is a sprite -- the
Gmail M in its four colours on a white square of its own in the app bar, the
same M doubled on the flat screens, Google's four loading dots, and the form's
cursor. A three-pixel font has no bold face that reads, so unread mail is told
the way Gmail tells it, by the paper: white with a dot for unread, grey for
read.

**Drawing is three stages.** A painter only writes characters into a 28 x 64
shadow in WRAM; `scr_put()` compares as it copies and marks just the tiles that
changed. Between frames the main program composes the first dirty row into a
stage in console RAM -- two glyph-row lookups and an `ORA` per tile row, from
tables `mkgfx.py` lays out page-aligned in R7 -- and the interrupt at line 231
switches the screen off and copies it in, with the palette, the attributes and
the body store's transfers, for as long as its budget lasts. A whole new
screen is quicker with the screen off for a few frames, so the painters do
that (`scr_begin()`/`scr_end()`), and everything after -- a selection moving,
a key echoed, a line scrolled -- goes through the shadow while the screen
stays on.

Two things here took a debugger to find, and both are comments at the place
they bit. The drain's budget is not a speed setting: a drain that runs past the
end of the vertical blank leaves the screen being switched on mid-frame, that
frame comes out blank, and the next drain writes VRAM while the PPU is
rendering, which is how the attribute table filled with glyph bytes. And
switching rendering off is not free either: doing it during a line's sprite
fetches, which is exactly when the line-231 interrupt arrives, corrupts a row
of OAM that the PPU then overwrites with row 0 when rendering resumes -- after
the frame's DMA -- and the app bar's white square vanished. The store now
waits for the middle of line 232.

**The message body lives in CHR-RAM** (`GM_FAR_BODY`). 8K of WRAM is every
variable the program has; the screen and the sprites use 20K of the 128K
CHR-RAM, and the other 108K hold 1728 rows of 64 -- a long message is safe, a
465-row one from a real mailbox included. The CPU reaches it only through the
PPU, so a row's bank goes into R5 -- a 1K window at `$1C00` no sprite draws
from -- and the drain moves rows in the blank, writes through a ring of four in
console RAM so a body arriving off the network rarely waits, reads one at a
time. The core sees two calls, `body_row()` and `body_put_rows()`, and
`tests/farbody.c` puts the same contract on the host with fences and poisoned
copies. The reader scrolls a line by moving nineteen rows it already has in
the shadow and fetching one.

**One bank per screen.** The fixed half (`$C000`) and R7 (`$A000`, never
switched) are the 24K every bank can call: the runtime, fujinet-lib, the
display engine, the font, and the core but for the network. `net.c`, `clock.c`
and `hwm.c` go to the NET bank under `nb_*` names (`NET_RENAMES`), and each
screen -- BOOT with the flat screens, INBOX, READER, COMPOSE with the
on-screen keyboard -- has an 8K bank to itself at `$8000`. `src/nes/tramp.c`
gives gmail.h's names to all of it: one-line stubs through cc65's
`#pragma wrapped-call`, whose `bank_tramp` (`crt0.s`) maps the bank and puts
the caller's back. `ui_error()` is the one with something to do on the way:
`gm_stage` points at a literal in the NET bank, which shares the window with
BOOT, so the words are copied across first.

**Two FujiNet behaviours this bus does not share** with the others, both in
`src/net.c` under `__NES__`. A failed open comes back as device error 144 with
no protocol status beside it, so the client asks for one, as it does on
SmartPort and DOS -- otherwise an unauthorized grant reads as a timeout. And
this FujiNet's NDevice forgets a channel at its close, so the status that
follows a send always answers 207, *not connected*: the verdict is the close's
own ACK or NAK, and that is what the NES reports.

The splash waits for the cartridge's link bit before main() asks the FujiNet
anything, for up to fifteen seconds, because straight after power-on the first
question goes out before it can be answered.

On the cartridge's MAME model, which reloads the scanline counter a line later
than MesenCE and the hardware, build with
`make nes NES_SHOT_ASFLAGS="--asm-define IRQ_EARLY=-1"`.

## H89 implementation notes

A CP/M and HDOS program for the Heathkit H89 and its H19 terminal: z88dk (sccz80),
fujinet-lib's H89 bus over the FujiNet card's 82C55 at 0D0H. The terminal
layer — `h19.c`, `con.c`, `kbd.c` — is the Google Calendar client's H89 port,
which took it from fujinet-config, and the chrome follows that client too, so
the two read as one family on the one machine.

**The screen is on the far end of a 9600-baud line.** The H19 is a terminal,
about a thousand characters a second, and the program cannot read back what is
on it — so nothing here writes to it directly. Every painter writes cells into
a copy of the screen, and `src/h89/h19.c` sends only what differs from what
the terminal already shows, once per wait for a key. A whole inbox is about
two kilobytes, two seconds; moving the selection is a couple of hundred bytes.
What follows from it:

- **Busy is said in place.** A refresh puts `Opening mailbox...` on the inbox's
  own status row and the wait on the 25th line, and the list stays where it
  is; only boot, with nothing on screen yet, uses the flat busy screen. The
  progress bar is the 25th line too — reverse cells for what is done, the
  checkerboard for what is not — and each step of it is a few bytes.
- **The reader scrolls with the terminal's delete and insert line.** A line
  down changes every row of the body, which no difference can make cheap, so
  `h19_scroll()` moves what the terminal shows with `ESC M` at one end of the
  frame and `ESC L` at the other, and the difference then sends the one line
  that came in: about 100 bytes, against 800 for a page.
- **A sent message is said on the form.** `Message sent` goes on the status
  row of the form it was sent from, rather than on a flat screen that would
  cost a whole screen before the caller paints its own back.

**The H19's graphics characters** draw the rest: the inbox is a table with
ruled columns, labels set into its top rule and the page into its bottom one,
and the column lines are painted in the bar's video so the selection is one
piece with the lines running through it. The reader and the form are framed
boxes, which is why `BODY_COLS` is 76 here and `MSG_ROWS` 19. The unread
marker is the H19's bullet and the caret its arrow. The mark on the flat
screens is the Apple's stencil with its staircases straightened: the H19 has a
triangle filling the upper-left half of a cell and one filling the
upper-right, and reverse video turns each into its opposite, so all four
half-cells a diagonal edge can leave are there and the M's strokes run
straight. The header's small mark is an envelope in line characters, its flap
the terminal's two diagonals.

**The send verdict is the close's, not STATUS's.** The H89's FujiNet is the
NDevice firmware, which drops the channel at a close that succeeds, so a
STATUS after it answers 207 (not connected) whatever happened. `gm_send_end()`
takes the close's own ACK or NAK instead, and after a NAK asks STATUS once for
the adapter's reason, which a failed close leaves behind. `open_error()` gained
`__H89__` for the same family of reason: the H89's bus layer answers a refused
open with device error 144 and never writes `fn_network_error`, so the 212
authorize-in-the-Web-UI error has to be asked for. On this bus
`fn_default_timeout` is in seconds, so `TMO_LONG` is exactly 90.

**Memory is the limit, not speed.** z88dk links from 0100H, sets the stack at
the BDOS and runs over the CCP. The smallest system worth running on is the
62K one FNDISK needs, BDOS at D806H; `tools/h89/budget.py` runs after every
link and fails it past D406H (a 1K stack), because past the BDOS it does not
fail politely — the startup clears BSS, wipes the BDOS with it, and hangs. The
program ends at about CC50H, almost 2K clear of it, with 160 body rows; the
canned-data build, which carries the wire data too, has 1.3K. The same script
cuts the `.COM` where BSS begins: z88dk writes BSS into it as zeros, which
would end it past the 62K CCP, and the CCP would refuse it as a BAD LOAD.

**HDOS has 44.5K where CP/M has 54K, so it has overlays.** HDOS loads a
program at 2280H and keeps everything from S.SYSM - S.OMAX up for itself and
its drivers: D090H with FN: loaded, as it is when the program runs from a
FujiNet disk. Three screens' code takes turns in a 5.5K window at 2480H -- the
index fetch, the inbox and reader together, and the form -- read when wanted
from the end of `GMAIL.ABS`, which HDOS leaves open on channel -1 whichever
disk it came from (`src/h89/ovl.asm`). A call into one is marked `GM_OVL`
(sccz80's `__banked`) and goes through `banked_call`, which loads the overlay
and, on the way back, the caller's if it was displaced. Opening a message and
going back loads nothing; a page change or the form loads one or two, a few
seconds each from an H17. `tools/h89/hdosovl.py` fails the link on any other call
into an overlay, an overlay bigger than the window, or BSS past D090H, then
packs the overlays onto the file. BSS is not in the file, so
`src/h89/tpa.asm` checks that HDOS has room for it before clearing it. The
reader keeps 132 body rows to CP/M's 160.

z88dk's sccz80 has one trap worth knowing: arithmetic on a function call's
pointer result (`h19_line(row) + col`) is scaled as if it pointed at ints, so
the text lands at twice the column. Through a variable it is a byte pointer
again (see `scr_field()`).

## ZX Spectrum implementation notes

z88dk's `+zx` target with sccz80, a tape at 8000h, for a 48K Spectrum or any
bigger one. fujinet-lib's zxspectrum target talks to the card's mailbox, which a
call pages in over 2000h-2FFFh and pages out again. Nothing of the program ever
runs from there.

**The screen is the Spectrum's own:** a bitmap with one attribute byte per 8x8
cell, so two colours a cell, and the whole layout is built on that. Text is the
ROM's font. `font.c` copies it from 3D00h at start-up into RAM, and
`blit.asm` draws from that copy, eight bytes and an attribute a cell. Only the
48 BASIC ROM has the font there. A tape started from 128 BASIC has found it
paged in on every model tried, but if it isn't, the copy pages it in through
the ROM's `BANKM` and `BANK678` and puts them back. On a 48K, 7FFDh is never
written: the card would take the write to mean a 128K. The copy draws ASCII's
`^` and `` ` `` where the Spectrum draws `↑` and `£`. Bold is the font ORed with
itself a pixel to the right. Pixel row 0 is blank in every glyph that reaches
the screen, so the thin rules under the app bar and above the panel and hints
are drawn there and take no row.

**The look is Gmail on the web:**
- a white page, the four-colour M (`tools/zx/mkart.py`, each stroke in its own
  column of cells, so no cell needs three colours) and a double-height "Gmail";
- unread mail in bold on BRIGHT white, read mail plain on normal white, which
  is the Spectrum's light grey;
- the selection in cyan;
- an initial on a colour for each sender, as in Gmail's phone app;
- the compose window under a black title bar;
- Google's four colours in the loading bar.

The border turns blue during each device call.

**Memory:** code, data and BSS run from 8000h, and `budget.py` holds them under
FE00h. The stack is under the UDGs at FF58h. The message body (`GM_BODY_AT`,
224 rows of 32) and the font's copy sit in 6000h-7FFFh. That RAM is free once
the loader has run: its `CLEAR 32767` stays in force, and nothing returns to
BASIC. The tape leaves BSS out (`CRT_TRIM_BSS`), because the crt clears it as
it starts. The console driver the crt links whatever the program does is
pointed at a `RET`, which saves 1.6K.

**Time:** the ROM's IM 1 interrupt stays on, counts `FRAMES` and wakes
`plat_vsync()`'s `HALT`. While a library call has the card's window paged in,
the card answers that interrupt and the counter stands still, which is what
tick.c's resync is for. The keyboard is read straight from the ULA. A key
counts once two scans a frame apart agree, because `CAPS SHIFT` and a digit
pressed together can reach the scan a moment apart.

**The send verdict** is the close's own reply, as on the NES: the card's
FujiNet is the NDevice code, where a STATUS after any close answers 207.

## Challenger 1P implementation notes

cc65's `osic1p` target, for a C1P or Superboard II with the FujiNet card:
8K on the 600 board and the card's 24K at 2000h-7FFFh, a 0.983 MHz 6502, and
nothing that interrupts. fujinet-lib's osic1p target talks FujiBus to the card
through its pipe at C200h.

**Two programs, one disk.** The layout is a build each (`OSI_LAYOUT`): 24x24,
the part of the 32x32 screen a TV shows, and 48x12 of the Series II's 64x16.
The boot track (`tools/osi/boot.s`, the card's own boot track with a choice)
asks the card for CONFIG's screen setting and loads one. Each lays out the
portable knobs its own way: ten messages a page on both, 18 reader rows at 24
columns and 9 at 48.

**The screen is the C1P's own:** a character a cell from the character ROM,
written straight into screen memory by `scr.s`, a few dozen cycles a cell,
which swaps the ROM's `|` `}` `~` into place (cc65's osic1p target swaps them in
string literals, so the program's own text has none). With a 630 board the
cell has a colour nibble too: one hue, lit dots bright and the rest dim
(inverted, the other way), so the only colour text on white is none at all.
The look is Gmail's white page: unread black on white, read grey on white, the
selection a light blue band, each sender's initial on a tile of colour, the
compose window under a black title bar, the loading bar in Google's four
colours. The M is `tools/osi/mklogo.py`'s: the real logo's five shapes, each
cell the ROM glyph nearest its colour's dots. Without colour it is white on
black, with `◆` for unread and `▶` for the selection.

**Memory:** the program and its variables need more than the 31K between
0200h and 8000h, so the inbox's and reader's painters with both fetches, the
wrapping and the read marks are one overlay, and the compose form with its
fields another (`src/osic1p/ovl.c`). Each is read off the disk into a window
at the top of memory when it is wanted, by the 610's track reader from
M.U.L.E.'s port (`track.s`): about 0.75 s for the list's, 0.5 s for the
form's, the first time and each time they swap. The portable code calls
`gm_fetch_index`, `hwm_*` and `compose_*` by those names, which are doors that
read the overlay in first; the overlays' own are built under other names
(`tools/osi/build.mk`), and `net.c`'s fetches go to the list's overlay through
pragmas beside the H89's. `tools/osi/ovlcheck.py` fails the link on any call
into an overlay from outside it. Most variables are below the program
(`LOWBSS`), the C stack is moved to 0F00h (it has been seen 56 bytes deep),
and the message's rows (`GM_BODY_AT`) fill what is left under the window: 268
rows of 24, 137 of 48.

**Time and keys:** the clock is the card's TICK, an 8-bit millisecond count
folded into 16 bits wherever anything waits: the key waits, the pipe's byte
wait (`portio.c`), the FujiBus call's sums (`fujibus.c`), the floppy reader.
The keyboard is the program's own matrix scan (`kb.s`, `input.c`), every 8 ms
from that same fold, so a key tapped while the FujiNet works is kept: cc65's
`kbhit()` is the ROM's routine, which gives `RUB OUT` and `SHIFT`-`O` the same
code. The FujiBus call is the program's own copy of the library's too: it
waits for a reply `fn_default_timeout` seconds, as on the Atari and the H89,
where the library's waits 15, sooner than an inbox's open can answer.

**The send verdict** is the close's own reply, as on the NES and the ZX
Spectrum: the card's FujiNet is the NDevice code.

**Back to CONFIG:** `ESC` from the inbox sets the boot mode and jumps to the
ROM's reset; the card boots CONFIG at its next `D` (firmware #2839).

## Limitations

Inherited from the adapter and the original, not accidents of the port:

- **Sending needs re-authorization.** The scope grew from `gmail.readonly`
  alone to include `gmail.send` when compose arrived, and an existing grant
  never gains a new scope — a grant stored before that fails every send with
  167 (`Google access denied`) until Google is re-authorized in the FujiNet
  Web UI. Browsing is unaffected either way.
- **No delete, and no server-side mark-as-read.** Compose, reply and forward
  are the whole write surface; there are no CC/BCC fields and no drafts —
  a draft abandoned at the `Send?` ask is simply discarded.
- **A forward re-flows the original.** The client only keeps the body as
  wrapped display rows, so what it forwards is the message at this screen's
  width (24–78 columns), and a forward that would exceed the adapter's 16K
  draft cap is cut at a row boundary with `[forwarded message truncated]`.
- **On the NES, the ZX Spectrum and the Challenger 1P a refused send cannot
  say why.** The
  commit's verdict there is the close's ACK or NAK and nothing more, so any
  refusal reads as `Draft rejected`.
- **The Apple II reports sends optimistically.** The IWM bus layer discards
  the commit verdict the close latches, so a rejected or failed send still
  shows `Message sent` there. Open-side and write-side failures still report
  normally; the other buses report the real verdict.
- **Inbox only.** The adapter accepts any label as a folder; the folder name is
  hardcoded here.
- **Read/unread is local**, a single 8-byte timestamp in a FujiNet appkey
  (creator `"GM"`, app 1, key 0). A message is unread when it is strictly newer
  than that mark, so opening an older message marks everything older read too,
  including newer ones you skipped. Gmail's list order is not strictly by
  timestamp either, so an occasional entry can flip. The date column is what
  makes any of that visible — it is the same value the mark is compared against.
- **Dates are UTC without a clock, and there is no wall clock either.** Both
  come from `clock_get_time`, so a FujiNet with no clock device registered, or
  an unset `[General] timezone`, labels everything in UTC and shows no `HH:MM`
  at all. Nothing else breaks. On the Adam that call goes to AdamNet device
  `0x03` directly, because fujinet-lib has no clock for this bus — under ADAMEm
  it needs `0x03` in the forwarding mask, or the same thing happens for the
  same reason.
- **Slow first paint.** A 16-entry listing is roughly nineteen sequential
  upstream HTTPS round trips inside a single open, and can take 30–60 seconds.
  The CoCo asks for 11 at a time, and the Challenger 1P 10, because that is
  what their screens show.
- **No character set conversion.** Anything above plain ASCII becomes a single
  `?` per run; there is no RFC 2047 or UTF-8 decoding anywhere.
- **HTML-only messages show raw markup** — the adapter falls back to
  `text/html` without stripping tags.
- **Message numbers are positions, not stable ids: new mail shifts them.** The
  adapter resolves a number against the folder's current message count, so a
  reply is only as safe as the listing it was launched from. Reading a message
  and then spending several minutes typing a reply leaves a window in which the
  inbox can lose a message and the send comes back `170` — the error screen
  says to refresh, and nothing typed is lost when it does. A reply retargeting
  a *different* message rather than failing is the same hazard with a worse
  ending, and the only real fix for either is a stable id on the wire.
- **A body line that will not wrap is refused.** The form's wrap is one line
  deep: when the line below is already too full to take the word, the keystroke
  is dropped exactly as it was before there was any wrapping. Typing forward
  through a fresh reply never meets this; going back and inserting into the
  middle of a full block can.
- **The wall clock drifts between resyncs.** Nothing counts frames while
  fujinet-lib is talking to the device, and on the CoCo the DriveWire read
  masks the interrupt that maintains `TIMER` at all, so every fetch costs the
  clock its own duration. The half-hour resync bounds it. A PAL CoCo drifts a
  further 20%, because a 6847 cannot be asked which it is.
- Bodies longer than `BODY_ROWS` wrapped rows are truncated, flagged with a
  trailing `+` on the page indicator.

---

## Layout

```
src/            portable core
  gmail.h       every shared type and the plat_* / ui_* contract
  main.c        boot, the inbox loop and the reader loop
  net.c         the four device specs, the streaming read, the draft
                channel, canned data
  form.c        the compose form model -- fields, validation, the draft bytes
  compose.c     the compose screen -- the editor loop and the cursor
  body.c        message body ingest -- line endings, overflow, truncation
  wrap.c        greedy word wrap
  sanitize.c    charset clamping
  date.c        epoch seconds to a rendered date column
  clock.c       the UTC offset, the year and the time of day, from one
                device read at boot and every half hour after it
  tick.c        the wall clock between those reads, off the frame counter
  hwm.c         the read/unread high-water mark, in an appkey
src/atari/      Atari 8-bit backend
  platform.h    geometry, palette, internal API
  screen.c      the screen-RAM blitter
  ui.c          every painter
  dli.c         colour bands
  dlihw.s       the interrupts and the vertical blank hook
  pmg.c         the player/missile "M"
  timer.c       RTCLOK, and the PAL/NTSC frame rate
  input.c       key mapping, and the poll the key waits spin in
  key.s         the read itself, KEYBDV without cc65's cursor
src/apple2enh/  Apple //e (enhanced) backend
  platform.h    geometry, MouseText codes, internal API
  screen.c      the 80-column blitter and the screen-code mapping
  blit.s        the aux/main column split
  ui.c          every painter
  logo.c        the "M" in one bit
  timer.c       the frame counter this machine does not have of its own
  input.c       key mapping and the key poll
src/coco/       Tandy Color Computer backend
  platform.h    geometry, the SG4 macros, internal API
  screen.c      the 32x16 blitter, plus plat_init/shutdown/net_begin/net_end
  ui.c          every painter
  logo.c        the "M" as semigraphics byte tables
  timer.c       the frame wait, and TIMER extended past its 16-bit wrap
  input.c       key mapping and the key poll
  include/      <string.h>, <stdlib.h> and <stdint.h> shims for CMOC
src/adam/       Coleco Adam backend
  platform.h    geometry, the GRAPHICS II address macros, the palette
  screen.c      the attribute-plane blitter, plus plat_init/shutdown/net_*
  ui.c          every painter, and the three SmartKey legend sets
  logo.c        the Gmail "M" as four hardware sprites
  timer.c       the frame wait -- a HALT on the VDP's NMI -- and the count
  input.c       SmartKeys, key mapping and the key poll
  clock_adam.c  clock_get_time() -- fujinet-lib has none for this bus
  fuji_adam.c   the adapter probe, whose library version inverts its bool
src/msdos/      MS-DOS backend
  platform.h    runtime geometry, attribute roles, CP437 glyphs, internal API
  screen.c      the video probe, the attribute tables and the direct blitter
  ui.c          every painter, at both widths
  logo.c        the "M" as coloured CP437 blocks
  timer.c       the BIOS tick at 0040:006C, 18.2 Hz
  input.c       INT 16h key mapping and the key poll
  clock_msdos.c clock_get_time() -- fujinet-lib has none for this bus
  fuji_msdos.c  the adapter probe, guarding a null INT F5 vector
  net_msdos.c   network_error/read/write and the open, replacing library bugs
  AUTOEXEC.BAT  @ECHO OFF and GMAIL, copied onto the disk with mcopy -t
src/nes/        NES backend (the FujiNet NES cartridge, MMC3)
  platform.h    the backend's internal API, glyph codes, input events
  neshw.h       the banks, the CHR layout, the interface to crt0.s and ppu.s
  gmail-nes.cfg the linker config: sixteen PRG banks, one per screen
  crt0.s        header, start-up, the NMI and the scanline IRQs, bank_tramp
  ppu.s         the composer and the blank-time drain
  scr.c         the text shadow, attributes, screen-off painting
  bodystore.c   the message body in CHR-RAM (GM_FAR_BODY)
  tramp.c       gmail.h's names for the banked code; the link wait
  header.c      the app bar, the hint bar, the clock
  sprites.c     the Gmail M, the busy dots, the cursor
  input.c       the controller, the Famicom keyboards, the frame wait
  ui_boot.c     BOOT: setting up, and the flat screens
  ui_inbox.c    INBOX: the list
  ui_reader.c   READER: one message
  ui_form.c     COMPOSE: the form and the on-screen keyboard
assets/nes/     the font and the sprites, as text art
src/h89/        Heathkit H89 (CP/M and HDOS) backend
  platform.h    geometry, the graphics glyphs as string bytes, internal API
  h19.c         the H19's screen: two copies, sent by difference; the scroll
  con.c         raw console I/O: the CP/M BIOS jump table, or HDOS's SCALLs
  kbd.c         the H19's escape sequences decoded into key codes
  screen.c      cells into the copy: fields, rules, boxes, the 25th line
  ui.c          the chrome, the flat screens and the in-place busy screens
  ui_*.c        the painters of one screen each, so each rides its overlay
  logo.c        the "M": a stencil with triangle edges, and a line envelope
  timer.c       the 2 ms tick, folded into 50 frames a second
  input.c       key mapping, the colour keys, and the flush before each wait
  ovl.asm       HDOS: the overlay loader, banked_call
  tpa.asm       HDOS: the room for BSS checked before it is cleared
  mmap.inc      HDOS: z88dk's memory map, plus the overlays
src/zxspectrum/ ZX Spectrum backend (the FujiNet card)
  platform.h    geometry, attribute roles, styles, internal API
  blit.asm      glyph runs in the ROM font, bold and rules; the console's RET
  screen.c      fields, attributes, tall text and pictures
  font.c        the ROM font's RAM copy, paging the 48 BASIC ROM in if need be
  art.c, art.h  the Gmail M at two sizes (tools/zx/mkart.py writes them)
  ui.c          every painter and the key hint rows
  input.c       the ULA keyboard scan, Kempston, repeat and caps lock
  plat.c        start-up, the card check, FRAMES, the border, back to CONFIG
src/osic1p/     OSI Challenger 1P backend (the FujiNet card)
  osi.h         the machine: its memory map, the two layouts, the 630's colours
  platform.h    the backend's internal API, glyphs, colour roles, overlays
  gmail.cfg     the linker config: LOWBSS, the stack, the body, the window
  plat.c        start-up, the card's settings, the TICK clock, back to CONFIG
  stack.s       the C stack moved below the program
  kb.s          the keyboard matrix, read whole and settled
  input.c       keys, repeat, and the waits
  scr.s         text into screen memory, and colour; screen.c sets it up
  ui.c          the flat screens, the hints, the clock, the cursor, the doors
  ui_list.c     the inbox and the reader (the list's overlay)
  ui_form.c     the compose form's screen (the form's overlay)
  ovl.c         the overlays: reading them in, the doors into them
  track.s       the 610's floppy, a track at a time
  portio.c      the card's pipe, with the clock and keys in its wait
  fujibus.c     the FujiBus call, with a timeout in seconds
  art.c         the Gmail M, two sizes (tools/osi/mklogo.py writes it)
tools/osi/      the Challenger 1P's build (build.mk, boot.s, mkdisk.py,
                ovlcheck.py, mklogo.py) and its rig (rig/)
tests/          host-native tests, built once per screen shape
tools/          headless capture and decode, per platform
intv/           the IntyBASIC original, built on its own
mekkogx/        the cross-platform build template
```

`SRC_DIRS = src src/%PLATFORM%` globs each backend directory, so adding a file is
all that is needed to build it. `src/coco/include/` holds no `.c` files, so the
glob steps over it and it reaches the compiler only as an `-I`.

Built on [MekkoGX](https://github.com/FozzTexx/MekkoGX), a cross-platform build
template for retro machines: that glob is what picks up `src/atari/`,
`src/apple2enh/`, `src/coco/`, `src/adam/`, `src/msdos/`, `src/zxspectrum/` and
`src/h89/` automatically (the last through `PLATFORM_COMBOS`, which maps `h89-cpm` and
`h89-hdos` to it), and
`FUJINET_LIB` is what fetches and links
fujinet-lib. `mekkogx/platforms/apple2enh.mk` is a copy of `apple2.mk` rather
than an include of it, because `common.mk` derives `PLATFORM` from the file that
included it.
