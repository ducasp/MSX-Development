# MSX2ANSI Library Source Code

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
- Supports SGR 4/24 underline, SGR 21 double underline and SGR 9/29
  strike-through. Decorations include spaces and blink with the glyph.
- Supports `?25l` and `?25h` cursor visibility.
- Supports DEC Special Graphics (ACS) line drawing via `ESC(0`/`ESC(B)`,
  SGR `10`/`11` font selection, and gated `ESC)0` + SO/SI for older
  VT100-style terminfo entries.
- Consumes OSC, DCS, APC and PM payloads instead of printing them.
- Supports some VT-52 terminal commands
- Supports attaching a callback function to handle sending cursor position information
- Supports a sprite cursor

See `../README.MD` for usage examples and version history.

All source code and binaries: 
(c)Tobias Keizer (original version of ANSI-DRV.BIN)
(c)2019-2026 Oduvaldo Pavan Junior - ducasp@gmail.com (modified version, adding sprite cursor and fixing a few bugs and adding some features, remember, all hard work on the rendering engine was done by Toby!)

Thanks to Piter Punk for his contributions on making msx2ansi better suited to present text from Linux daemons!

All code can be re-used, re-written, as long as the source code of changes is made public as well and the original authors are credited.
