# MSX2ANSI

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/R6R2BRGX6)

MSX2ANSI is based on ANSI-DRV.BIN, an amazing piece of software by Tobias Keizer!

It is a very, very, very fast ANSI COLOR Text Rendering engine for MSX2 and beyond.

It is an SDCC library that can be freely used on any MSX2 or higher project. :)

It has the following features:

- Supports all ANSI commands expected for a 16 color ANSI terminal, as defined
  in http://ansi-bbs.org/ansi-bbs-core-server.html. Bold, reverse, concealed
  and blink are supported. Faint is not supported: G6 mode has a 16 color
  palette and faint would need at least 24 colors.
- Supports SGR 90-97 and 100-107 bright colors by selecting palette entries
  8-15. It does not redefine the palette.
- Supports SGR 5/6/25 blink using V9938 page alternation. SGR 6 rapid blink
  uses the same 0.5 s hardware rate. The sprite cursor is hidden while blink
  is active and restored when the last blinking cell is cleared.
- Supports `?25l` and `?25h` cursor visibility.
- Supports DEC Special Graphics (ACS) line drawing via `ESC(0`/`ESC(B)`,
  SGR `10`/`11` font selection, and gated `ESC)0` + SO/SI for older
  VT100-style terminfo entries.
- Consumes OSC, DCS, APC and PM payloads instead of printing them.
- Supports some VT-52 terminal commands
- Supports attaching a callback function to handle sending cursor position information
- Supports a sprite cursor

Usage examples:

- ANSDMP (RAM library test runner):
  https://github.com/ducasp/MSX-Development/tree/master/SDCC/ANSDMP
- TELNET (RAM library):
  https://github.com/ducasp/MSX-Development/tree/master/UNAPI/TELNET
- TELNET ROM (ROM library):
  https://github.com/ducasp/MSX-Development/tree/master/UNAPI/TELNET%20ROM

# MSX2ANSI v1.10:

This version adds underline and strike-through text decorations.

- SGR `4` enables a single underline on font row 8 (1-based), SGR `24` clears
  it. SGR `21` selects a double underline on rows 6 and 8. SGR `9` enables a
  strike-through on row 5 and SGR `29` clears it. SGR `0` clears everything.
- Decorations are drawn for spaces as well as glyphs, so underline runs stay
  continuous across word gaps. They combine with colour, bright colours,
  reverse video and bold.
- Blink and decoration combine: the glyph and its decoration blink together,
  and the blink-off page contains no stray underline or strike line.
- The state is one byte, `TextDecor` (bit 0 underline, bit 1 double underline,
  bit 2 strike-through). The ROM variant places it at `0xC194`; the RAM
  library keeps it in its normal data block.
- `T25UL`, `T26STRK`, `T27DECOR`, `T28DSCRL`, `T29DEDIT` and `T30DBLNK` cover
  the feature, scrolling, editing and blink. `P06UL` and `P07ULBLK` (the
  8.3 name for the underline+blink workload) are the decoration performance
  workloads; see `TESTS/PERF_BASELINE.MD`.

# MSX2ANSI v1.9:

This version adds DEC Special Graphics (ACS) line-drawing support. The suite
now has 57 tests.

- `ESC(0` designates G0 as ACS; `ESC(B` restores G0 ASCII.
- `ESC)0` designates G1 as ACS; SO (`0x0E`) and SI (`0x0F`) switch between
  G1 and G0. SO/SI are only interpreted after a G1 designator, so the CP437
  low glyphs for `0x0E`/`0x0F` still print when no G1 charset was selected
  (`T11LOW`).
- ACS characters `0x5F`-`0x7E` are mapped to CP437 box-drawing glyphs in
  `V9938_PrintChar`. Unsupported DEC glyphs use the closest CP437 or ASCII
  fallback; the scan-line characters map to the single CP437 horizontal line.
- SGR `11` selects the ACS font (`ACSActive=1`); SGR `10` restores the primary
  font (`ACSActive=0`). `SGR 0;10` resets attributes first and then turns ACS
  off. These are the font selectors used by some ncurses terminfo `sgr`
  strings.
- `AnsiInit` clears the charset state. In the ROM variant the four state bytes
  are at `0xC180`-`0xC183`, outside the copied data block but inside the
  410-byte reservation. `BlinkEnabled` remains at `0xC17F`.
- `T16ACS.ANS` covers G0, gated G1/SO-SI, both resets, and the return of the
  low CP437 glyphs. `T17SGR.ANS` covers SGR 10/11 and the `0;10` reset order.

# MSX2ANSI v1.8:

This version adds the ANSI-BBS features and parser fixes below. The suite now
has 59 tests, including bright-color, blink, cursor-visibility, wrapped scroll,
reverse-index and deferred-wrap cases.

- Bright foreground and background: SGR 90-97 and 100-107 select palette
  entries 8-15 without redefining the palette.
- Blink: SGR 5/6/25 alternates between page 0 and a shadow page. SGR 6 rapid
  blink is rendered at the same 0.5 s rate. Page 1 holds the blink-off image,
  so each cell keeps its own text color and background. The sprite cursor is
  hidden while blink is active and restored when the last blinking cell is
  cleared.
- `EnableBlink` and `AnsiSetBlink` set the blink mode before `AnsiInit`. 0
  disables blink and any nonzero value enables it. The library does not
  initialize the setting, so call it to guarantee the mode you want. ANSDMP
  calls `EnableBlink(1)` so the blink tests run with a known setting.
- Deferred wrap is the default, like a VT100/xterm: the cursor stays in column
  80 and the next printable character wraps first. Call
  `AnsiSetWrapMode(0)` after `AnsiInit` for immediate wrapping.
- `ESC M` (reverse index) moves up one row, or scrolls the screen down on the
  top row.
- `?25l` and `?25h` hide and show the cursor.
- OSC, DCS, APC and PM strings are consumed instead of printed.
- SGR 7/27 keeps the logical foreground and background when colors change
  while reverse is active.
- Parser hardening: 32-byte command buffer with a hard limit, bounded
  parameters, ANSI defaults for zero/omitted values, EL/ED fixes, SGR 22/28,
  safe handling of 38/48 extended colors, SU/SD cursor refresh, and a safe
  default callback.

The ROM variant copies a 381-byte RAM data block to `0xC002`. Reserve 410
bytes there (`0xC002`-`0xC19B`); the block itself ends at `0xC17E`.
`BlinkEnabled` is at `0xC17F`, the ACS charset state is at `0xC180`-`0xC183`,
the deferred-wrap state is at `0xC184`/`0xC185`, the scroll region and tab
state are at `0xC186`-`0xC193`, and `TextDecor` is at `0xC194`. They are
outside the copied block and inside the reservation. `AnsiInit` clears the
ACS, wrap and decoration state. Call `EnableBlink` before `AnsiInit` in ROM
builds; if it is never called, the blink value is not initialized and the
library does not guarantee blink on or off. The TELNET ROM example reserves
the full 410 bytes.

# MSX2ANSI v1.7: 

Piter Punk provided the following fixes:

Fix on Backspace behavior, when called as sub on the first column it was not
behaving properly, causing the code to wander a print garbage

Fix on ErDis1, wrong opcodes used and it was not multiplying A contents

Fix on DO_HMMV, when doing a second pass, the second run would add the line
offset again in DYL, being that the value was already adjusted

And I have done this:

Minor improvments on unnecessary returns and unnecessary loading of parameters
that do not change at all

Fix on LineFeed, the previous version would always return cursor column to 0
on LF which was not correct

Ugly hack to fix Insert and Delete lines, work for now, beautyful code might
come in another release :)

Synchronet started to send non ANSI escape sequences all over the place and as
result, those codes are showing (as they should). I've disabled the output of
unknown CSI sequences due to a huge respect to HispaMSX administrator and
community, this shouldn't be mandatory and Synchronet team thinks otherwise,
if they know in advance through TELNET negotiations that the terminal is ANSI
they should never, ever, send a XTERM specific code to control mouse, but they
think it is ok and up to terminal programs to ignore it, big ego on their part

# MSX2ANSI v1.6: 

Piter Punk provided an initial support to ANSI DL (Delete Lines)

And I have done this:
Changed the way HMMC is handled in the code, this resulted in 7% faster 
rendering of HISPAMSX MSX boot logo Ansi Art on a z80 at regular speeds
Changed the way HMMM is handled in the code, it should be faster but it is 
difficult to determine the performance increase, anyway, code is cleaner and 
easier to understand as well
Changed how AnsiPrint and AnsiPutChar work, which results in 8% faster 
rendering of HISPAMSXMSX boot logo Ansi Art on a z80 at regular speeds. Total
is a 15% speed improvment!
Reworked YMMM function provided by PK to work faster not having to calculate on
the fly, doing all calculations before sending can save some time if VDP still 
is processing a command
Reworked CopyBlock provided by PK as CopyBlockDown and made it work calculating
before calling YMMM
Reworked ANSI DL provided by PK, it was not taking into consideration when 
cursor is at the last line or if deleted lines exceed line capability of screen
Created Insert Lines and CopyBlockUp that is used by it

# MSX2ANSI v1.5: 

This version has lots fixes and additions kindly provided by Piter Punk:
Added Support to CSI\#d (ANSI VPA), CSI\#e (ANSI VPR), CSI\#G (ANSI CHA), 
CSI\#I (ANSI CHT), CSI\#S and CSI\#T (ANSI Scroll), CSI\#X (ANSI ECH) and 
CSI\#Z (ANSI CBT)
Added Support to CSInb, ANSI REP, which repeats the last char
Rewrite HorizontalTab routine to move cursor to a tabstop
Added back HorizontalTab (0x09) handling
Added save and restore cursor VT100 control codes
Added support to concealed mode

This has been fixed by me:
CSI\#J had issues depending how many lines were scrolled
Fixed a few wrong characters in the table below 0x20
Fixed an issue where sometimes the background color would be wrong after ANSI 
delete commands

This has been improved by me:
Added the possibility of disabling cursor while putting text with 
AnsiPutChar through AnsiStartBuffer and AnsiEndBuffer, this might generate a 
more pleasant screen rendering without the cursor moving and also speed up 
certain operations like screen clearing and line deletions
Improved performance of ECH and fixed scroll down
Added proper support to FF (12 or 0x0C), it now clears the screen
Added support to CSI\#@ (ANSI Insert)

# MSX2ANSI v1.4

When "printing" character 7 (BELL) now it BEEPs properly
Piter Punk offered some help on a new way to call BEEP, which is more reliable, the previous way
was crashing on some configurations

# MSX2ANSI v1.3

Character 16 was not correct, fixed that

Piter Punk contributed with a fix for CSIm (no paramters), fixing a crash and a non-standard behavior

Piter Punk contributed with support for reverse colors mode

# MSX2ANSI v1.2

Added ESCx5 (turn off cursor) support
Added ESCy5 (turn on cursor) support
If a character is below 0x20 and not a screen control code, print it
Fix characters code 16, 17, 24, 25, 26, 27, 30 and 31
Probably not all characters below 0x20 (32) are correct... And it is very hard to achieve it with 6 pixels wide font


# MSX2ANSI v1.1

Fixed CSI J behavior when no parameter / 0 was choosen
Added CSI 1 J and CSI 2 J support
Fixed behavior when no parameters were given (it was not always correct)
Added CSI n P support for Linux telnet daemons

All source code and binaries: 
(c)Tobias Keizer (original version of ANSI-DRV.BIN)
(c)2019 - 2020 Oduvaldo Pavan Junior - ducasp@gmail.com (modified version, adding sprite cursor and fixing a few bugs and adding some features, remember, all hard work on the rendering engine was done by Toby!)

Thanks to Piter Punk for his contributions on making msx2ansi better suited to present text from Linux daemons!

All code can be re-used, re-written, as long as the source code of changes is made public as well and the original authors are credited.
