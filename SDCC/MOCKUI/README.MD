[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/R6R2BRGX6)

# MOCKUI

MOCKUI is a concept two-pane MSX-DOS 2 interface based on Pasha Zakharov's
work on MSXIRC. The idea is ported to SDCC and Fusion-C.

`MOCKUI.COM` is the phase 3 interface mock for the UNAPI SFTP client. It does
not use the network, UNAPI, or disk files beyond loading itself.

## Requirements

- MSX-DOS 2
- MSX2 or greater machine (V9938/V9958) with at least 128 KB VRAM

## 26.5-line SCREEN 0 layout

V9938 TEXT2 is configured with 212 scanlines (`R#9 = 0x80`). That produces 26
full 8-pixel rows plus the top four pixels of row 26, giving an 80-column
screen that is 26.5 text rows tall.

The VRAM layout in `src/screen0.c`:

- Pattern name table at `0x0000`: 80 x 27 bytes
- Pattern generator table at `0x1000`: 256 x 8 bytes
- Colour table at `0x0A00`: 10 bytes per row, one bit per character

There is no shadow PNT/CT buffer. `Sc0WriteRow()` sends a row's 80 characters
and 10 colour-mask bytes directly to the VDP with `OTIR`, with interrupts
disabled around the VDP address setup and transfer. `Sc0Init()` saves the
original screen mode and width; `Sc0Finish()` restores them, replaces the
system font, and clears the screen on exit.

## Character set and colours

The font in `src/screen0_font.h` is an 8x8 CP437 table. Glyph codes
`0x80`-`0x88` are replaced with half-height icons:

- `0x80`: active-pane arrow
- `0x81`/`0x82`: left-pane and right-pane icons
- `0x83`/`0x84`: up and down arrows
- `0x85`/`0x86`: left and right scroll arrows
- `0x87`/`0x88`: selection-track dot and marker

Those icons use the top four scanlines, so they fit in the half-height row 26.
Pane borders and title rules use the CP437 box-drawing glyphs. Filenames are
sanitized to printable ASCII before display so the icon codes cannot collide
with text.

Only two V9938 colour pairs are used:

- Normal: white ink on dark blue paper (`R#7 = 0xF4`)
- Alternate: black ink on cyan paper (`R#12 = 0x17`), with `R#13 = 0x70` to
  disable blinking

In TEXT2 the colour table is a per-character 80-bit mask, so the alternate
pair is applied to individual columns. The status line and the active half of
row 26 use it across their full width. An active pane title highlights only
its path text, and the selected row highlights only the 38-column content
area; the pane border columns stay in the normal pair.

## Screen layout

The interface has two 40-column panes. Each pane has a one-column border
around 38 content columns and 24 visible list rows.

- Row 0: pane borders and `Local:` / `Remote:` path titles
- Rows 1-24: directory entries, with synthetic `..` and horizontal scrolling
  for long names
- Row 25: function-key status text and room for future transfer progress
- Row 26: half-height per-pane indicators

The half-height indicators show the active-pane marker, local/remote pane
icon, up/down scroll availability, left/right horizontal-scroll availability,
and a 16-slot selection track with its marker.

The mock uses filler directory trees with nested folders, extra entries, and
long names so vertical scrolling, horizontal scrolling, and selection
highlighting can be exercised without a server. Tab switches panes, arrows
move or scroll, Enter enters a folder, and ESC exits. F1 opens the mock
Connect form, F2 opens the Transfer error popup, F3 opens Rename, F4 opens
Delete, and F5 is a placeholder.

## Shared popup layer

All dialogs use `src/popup.c` and `src/popup.h`. `PopupView` describes a frame
with text lines, editable fields, and buttons; `PopupField` handles single-line
editing in a 42-character scrolling window, including numeric input, masked
password input, cursor movement, insertion, Backspace, and Delete. Long names
in popup titles are clipped with `...` while keeping the title prefix. The
selected button is drawn in the normal colour pair inside the alternate-pair
popup frame.

## Build

Requirements are SDCC 4.1.0 with the old Fusion-C ABI, Fusion-C at
`C:\fusion-c\fusion-c`, and `hex2bin.exe` at `C:\fusion-c\hex2bin.exe`.

From `SDCC\MOCKUI`:

```powershell
powershell -ExecutionPolicy Bypass -File .\BUILD_MOCKUI_410.PS1
```

Output is `bin\Release\mockui.com` with `.ihx`, `.map`, and `.noi` files. The
current build ends around `0x6bc7`, below `0x8000`. A baseline `Makefile` is
included for reference.

The build script creates a temporary `SDCC\fusion-c` junction when needed and
removes it after building. `print`, `screen0`, and `popup` are shared with
`UNAPI\SFTP`; keep the copies in this folder and `UNAPI\SFTP\src` in sync when
changing them. Full build notes are in `UNAPI\SFTP\BUILDINSTRUCTIONS.MD`.
