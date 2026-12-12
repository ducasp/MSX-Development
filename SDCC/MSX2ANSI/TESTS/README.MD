# MSX2ANSI parser / rendering tests

These are **ANSDMP test files** for `SDCC/MSX2ANSI`. They are not unit tests: each `.ANS` file draws its own title and expected result on screen, and ANSDMP reports the VDP tick count at the end.

## Requirements

- MSX2 or better (V9938), 80x25, 16 colours.
- `ANSDMP.COM` from `SDCC/ANSDMP`.
- Copy the `.ANS` files to an MSX-DOS disk. All names are **8.3**, because MSX-DOS requires it.
- The files contain raw ESC bytes and CP437 glyphs. Do **not** open/save them with a UTF-8 text editor; use a binary/ANSI-aware editor only.

Run for example:

```
ansdmp T01COLOR.ANS
```

ANSDMP waits for a key after rendering and prints the number of VDP ticks (1/50 s PAL, 1/60 s NTSC).

Each `.ANS` file contains its own title and expectation text. Some tests deliberately clear or scroll the screen as part of the test; in those cases the bottom lines still identify the file and the expected result.

## Manual test harness

`SCRIPTS/` contains host-side helpers for manual before/after testing. They
prepare `SDCC/BIN/<batch>-<label>` bundles with `ANSDMP.COM`, selected `.ANS`
files, `RUN.md`, and `results.csv`. They do not drive the emulator; run the
tests on the MSX and record the results. See `SCRIPTS/README.MD`.

The existing baseline bundle is `SDCC/BIN/BASELINE-baseline` and contains the
44 already-validated tests plus the current `ANSDMP.COM`. The five new feature
tests are packaged separately in `SDCC/BIN/NEW-baseline` for the current-build
baseline run.

## Current baseline

The `Old v1.7 baseline` column records the original v1.7 library and is kept as the repro baseline. The current parser build (32-byte buffer, bounded parameters, zero defaults, EL/ED, SGR 22/28/38/48, SU/SD refresh) fixes those cases. `T06DED2` and `T11FF` remain intentional ANSI-BBS/xterm differences; `T11LOW` is CP437-only and cannot be compared on a UTF-8 Linux terminal.

The old v1.7 build could jump to address 0, corrupt VRAM or hang on `T08D20.ANS`, `T08ECPR.ANS` and `T08FTRU.ANS`. Run those last if you re-test the old library.

## Validation 2026-11-28

`IMAGESTESTB/` contains 24 MSX/openMSX captures covering the six priority groups. All show the intended fixed behaviour:

- `T02BLONG`, `T02CUP`, `T02CWRAP`, `T02EMPTY`
- `T03AIL`, `T03BDL`, `T03CSU0`, `T03DSD0`, `T03EREP0`, `T03FEDIT`, `T03GCURS`, `T03HCHA`, `T03HVPA`
- `T05BIG`, `T05EDGE`
- `T06AEL`
- `T07SGR`
- `T08C17`, `T08D20`, `T08ECPR`, `T08FEXT`, `T08FTRU`
- `T10ASU`, `T10BSD`

Two expectation strings were corrected after this run: `T03BDL0.ANS` now says `ROW15=OLD16, ROW16 BLANK`, and `T05BIG.ANS` now says `DCH256 (SATURATES TO 255)`.

Not covered yet: `T08B16` callback behaviour (needs the TELNET test), the ROM variant on real hardware, the remaining functional tests, and the performance baselines.

## Functional tests

| File | What it tests | Fixed expectation | Old v1.7 baseline |
|---|---|---|---|
| `T01COLOR.ANS` | 16 fg/bg colours, bold, reverse, conceal, resets | All labels/swatches correct; concealed text blank | PASS |
| `T02CUP.ANS` | `ESC[H`, `ESC[5H`, `ESC[;10H`, `ESC[10;H`, `ESC[0;0H` | A/C/G home, B at 5,10, D at 5,1, E at 1,10, F at 10,1 | FAIL (D/E/F/G) |
| `T02BLONG.ANS` | 4-digit CUP parameter `ESC[1000;1H` | X at bottom-left 25,1; no `1H` text | FAIL |
| `T02CWRAP.ANS` | 3-digit wrap `ESC[256;1H` | Y at bottom-left 25,1 | FAIL |
| `T02EMPTY.ANS` | Empty SGR field: `ESC[1;;31m`, `ESC[31;;1m` | Empty field is a 0 parameter; resets apply at that position | FAIL |
| `T03AIL0.ANS` | `ESC[0L` (insert line, zero) | One blank line at row 10; old row 10 moves to 11 | FAIL (may wipe screen) |
| `T03BDL0.ANS` | `ESC[0M` (delete line, zero) | One line deleted at row 10 | FAIL (may wipe screen) |
| `T03CSU0.ANS` | `ESC[0S` (scroll up, zero) | One-line scroll up, not 256 | FAIL (blank screen) |
| `T03DSD0.ANS` | `ESC[0T` (scroll down, zero) | One-line scroll down, not 256 | FAIL (blank screen) |
| `T03EREP0.ANS` | `ESC[0b` (repeat, zero) | One extra `C` (`ABCC`), not 256 repeats | FAIL |
| `T03FEDIT.ANS` | `ESC[0X`, `ESC[0P`, `ESC[0@` | One blank/deleted/inserted cell at ruler position 10 | FAIL |
| `T03GCURS.ANS` | `ESC[0A/B/C/D` | One step in each direction (default 1) | FAIL |
| `T03HVPA.ANS` | `ESC[0d` (VPA zero) | V at row 1, column 10 | FAIL (row 24) |
| `T03HCHA.ANS` | `ESC[0G` (CHA zero) | H at row 10, column 1 | FAIL (column 79) |
| `T04AIL.ANS` | `ESC[2L` at row 10 | Rows 10-11 blank, old rows move down 2 | PASS |
| `T04BDL.ANS` | `ESC[2M` at row 10 | Rows 10-11 deleted, old rows move up 2 | PASS |
| `T04CILOV.ANS` | `ESC[100L` beyond screen | Rows 3-24 blank, header intact | PASS |
| `T04DDLOV.ANS` | `ESC[100M` beyond screen | Rows 3-24 blank, header intact | PASS |
| `T05EDIT.ANS` | `ESC[3@`, `ESC[3P`, `ESC[3X` at col 10 | Rulers match the labels | PASS |
| `T05BIG.ANS` | `ESC[255@`, `255P`, `255X`, `256P` at col 40 | Keep cols 1-39; 40-79 blank | FAIL (ICH/DCH) |
| `T05EDGE.ANS` | `ESC[1@`, `ESC[1P` at col 78 | ICH leaves col78 blank / col79=old H; DCH leaves col78=old I / col79 blank | FAIL (old edge logic) |
| `T06AEL.ANS` | `ESC[0K`, `1K`, `2K` at col 10 | EL1 includes pos 10; EL2 leaves cursor at col 10 | FAIL (EL1/EL2) |
| `T06BED0.ANS` | `ESC[0J` at row 10 col 10 | Erase from cursor cell to end; rows 2-9 intact | PASS |
| `T06CED1.ANS` | `ESC[1J` at row 10 col 10 | Erase above/left including the cursor cell | FAIL (cursor cell remains) |
| `T06DED2.ANS` | `ESC[2J` | Clear and home (ANSI-BBS/MS-DOS behaviour) | PASS |
| `T06EINV.ANS` | `ESC[3J`, `ESC[3K` (unknown modes) | Ignored; grid unchanged | FAIL (acts as 0J/0K) |
| `T07SGR.ANS` | SGR 1/22, 7/27, 8/28, colours, 39/49, 0 | 22 clears bold, 27 clears reverse, 28 reveals | FAIL (22/28) |
| `T08A15.ANS` | 15-byte SGR `ESC[0;1;4;5;31;1m` | Only `VISIBLE_15`, no parameter text | PASS |
| `T08B16.ANS` | 16-byte SGR `ESC[0;1;4;5;31;44m` | `VISIBLE_16`; `ESC[6n` callback must stay registered | INFO (visual pass; TELNET callback is disabled) |
| `T08C17.ANS` | 17-byte SGR `ESC[0;1;4;5;31;4;1m` | Only `VISIBLE_17`; no parameter/PST text | FAIL (prints params + junk) |
| `T08D20.ANS` | 20-byte SGR `ESC[0;1;4;5;7;31;44;1m` | Only `VISIBLE_20`; no corruption | CRASH on old v1.7 |
| `T08ECPR.ANS` | 17-byte SGR + `ESC[6n` | `SURVIVED_CPR`, no crash | CRASH/HALT on old v1.7 |
| `T08FEXT.ANS` | `38;5;n`, `48;5;n`, `38;2;1;2;3` | Ignored; preceding colour remains; no sub-params applied as SGR | FAIL |
| `T08FTRU.ANS` | 19-byte truecolor `38;2;255;255;255` | Ignored; `TRUECOLOR_IGNORED` in normal colour | CRASH on old v1.7 |
| `T10ASU.ANS` | `ESC[1S`, then print X | X stays on screen row 10, col 10 | FAIL (row 9) |
| `T10BSD.ANS` | `ESC[1T`, then print X | X stays on screen row 10, col 10 | FAIL (row 11) |
| `T11CTRL.ANS` | BEL, BS, TAB, LF, CR | ABX, tab at col 9, LF keeps column, CR to col 1 | PASS |
| `T11LOW.ANS` | CP437 glyphs for low ASCII | Glyphs for 01-06, 0B, 0E-1F | PASS |
| `T11FF.ANS` | Form Feed (0x0C) | Clear screen and home | PASS |
| `T12WRAP.ANS` | 79/80/81 chars + CRLF | Immediate wrap at 80 when ANSDMP is run with `i`; default is deferred wrap | INFO |

### Black-on-black rows in the row/grid tests

`fillRows` cycles SGR `30`-`37`, and `fillGrid` uses `30 + (row mod 8)`.
Every row that lands on SGR `30` is deliberately black-on-black, so it looks
like an empty line even though its text is present. Examples: `ROW 04` in
`T03BDL0`/`T04AIL`/`T04BDL`, `ROW 12` after a shift, and rows 8, 16 and 24 in
the `T06*` grid tests. Those gaps are expected; judge the surrounding rows.

### Why the long SGR tests matter

The command buffer is only 16 bytes today. The safe maximum is 15 bytes including `ESC[` and the final byte:

- 15 bytes: the NUL terminator is still inside the buffer.
- 16 bytes: the terminator is written into `ANSI_CB`, disabling the `ESC[6n` callback.
- 17 bytes: the final byte overwrites `ANSI_CB`, the terminator lands in `PST[0]`, then the parameter copy overwrites it. After the command, the parser prints the parameter text and PST junk. If `ESC[6n` follows and no callback is registered, it can `CALL 0`.
- 18+ bytes: the parameter copy overlaps its source; parsing/state corruption gets worse.

The agreed target is a 32-byte command buffer with a hard bounds check; 64 bytes was considered excessive.

## New feature tests (Batch A/B/blink)

The five Batch A/B tests are included in the `NEW-baseline` bundle. Their
current-build results are the “before” baseline.

| File | What it tests | Fixed expectation | Pre-Batch-A baseline |
|---|---|---|---|
| `T09BRFG.ANS` | SGR `90`-`97` bright foreground, `39` reset | Eight distinct bright swatches | Codes ignored |
| `T09BRBG.ANS` | SGR `100`-`107` bright background, `49` reset, `EL2` with bright background | Eight bright blocks; row 7 red band | Codes ignored; blocks/EL2 black |
| `T13CURS.ANS` | `?25l` cursor hide | No cursor sprite at end | Private mode ignored; cursor visible |
| `T07RVS.ANS` | `7`/`27` logical colours with colour changes | Four swatches match their labels | Stored-colour swap shows wrong swatches |
| `T14STR.ANS` | OSC/DCS/APC/PM payload consumption | Only the `_OK` text appears | Payload is printed |
| `T15BLINK.ANS` | SGR 5 and SGR 6 blink with colour/reverse variants | All blinking words blink together; SGR 6 uses the normal 0.5 s rate; static text stays | Blink unsupported |
| `T15CURON.ANS` | blink on, then clear screen | No cursor during blink; sprite cursor restored after the clear | Cursor state not exercised |
| `T15S25.ANS` | 25 blink + 25 normal lines, 500 total | Shadow page stays aligned across scrolling | Blink unsupported |
| `T15S12.ANS` | 12 blink + 12 normal lines, 504 total | Shadow page stays aligned across scrolling | Blink unsupported |
| `T15S50.ANS` | 50 blink + 50 normal lines, 500 total | Shadow page stays aligned across scrolling | Blink unsupported |
| `T16ACS.ANS` | G0 `ESC(0`/`ESC(B`, gated G1 `ESC)0` + SO/SI, resets | Both boxes draw with CP437 line characters; literal letters after reset; `0x0E`/`0x0F` glyphs return after `ESC)B` | Letters printed; no box |
| `T17SGR.ANS` | SGR `11` ACS on, SGR `10` off, `SGR 0;10` reset order | Box after `11`; literal letters after `10`; red box then normal white literals after `0;10`; `10;11`/`11;10` order checks | Unknown SGR, no effect |
| `T18RI.ANS` | `ESC M` reverse index | Top-row `ESC M` scrolls down; row 10 `ESC M` moves up one row | Not implemented |
| `T18WRAP.ANS` | Deferred wrap default | Row 24 marker stays on row 24; 80 chars on row 25 leave the cursor in the last column without scrolling | Immediate wrap |
| `T19CSR.ANS` | DECSTBM `12;24`, IL 5 | Rows 12-16 blank, 17-24 = R12-R19, row 25 stays | Region ignored |
| `T20CSR.ANS` | DECSTBM `12;24`, DL 3 | Rows 12-21 = D15-D24, 22-24 blank, row 25 stays | Region ignored |
| `T21CSR.ANS` | DECSTBM `12;24`, LF at row 24 | Rows 12-23 = L13-L24, row 24 blank, row 25 stays | Full-screen scroll |
| `T22CSR.ANS` | DECSTBM `12;24`, `ESC M` at row 12 | Row 12 blank, rows 13-24 = I12-I23, row 25 stays | Full-screen scroll |
| `T23TABS.ANS` | `CSI 3g`, HTS `ESC H`, custom tabs | With `t`: Y at column 10; B at column 79 after the label. With `n`: Y at column 8; B at column 24 | HTS sets a tab in BBS mode, or tabs are fixed |
| `T24WRAP.ANS` | `CSI ?7l` / `CSI ?7h` | No-wrap: Y at column 80, row 4 empty. Wrap: A stays at column 80, B wraps to row 7 column 1 | `?7h`/`?7l` unsupported |
| `T25UL.ANS` | SGR `4` / `24` single underline | Line on font row 8, including spaces; colours, reverse and bold preserved; `24` clears | Decorations unsupported |
| `T26STRK.ANS` | SGR `9` / `29` strike-through | Line on font row 5, including spaces; colours and reverse preserved; `29` clears | Decorations unsupported |
| `T27DECOR.ANS` | SGR `21` double underline and decoration combinations | Two lines on rows 6 and 8 for `21`; `4`/`9` combine; SGR `0` clears all | Decorations unsupported |
| `T28DSCRL.ANS` | Decorated text with DECSTBM `12;24` and LF at row 24 | Decorated rows scroll inside the region; row 25 stays | Region ignored |
| `T29DEDIT.ANS` | Decorated text with DCH/ICH/EL/ED | Erased/inserted/deleted cells take their decoration with them | Decorations unsupported |
| `T30DBLNK.ANS` | SGR `5` combined with underline, strike and double underline | Decoration blinks with the glyph; the blink-off page shows no line or text | Blink/decor unsupported |

`T16ACS` also verifies the G1 gate: without a prior `ESC)0`, `T11LOW` keeps
printing the `0x0E`/`0x0F` CP437 glyphs. `T17SGR` verifies that SGR `11`/`10`
control the ACS font directly and that `0;10` resets attributes before turning
ACS off. The ROM variant was checked with a temporary `-DANSI_TEST` TELNET ROM
build; real-ROM hardware validation is still pending.

Deferred wrap is the default: a character printed in column 80 leaves the
cursor there and the next printable character wraps first. `AnsiSetWrapMode(0)`
restores immediate wrapping. Run `T12WRAP` with the optional `i` argument
(`ANSDMP T12WRAP.ANS i`) when checking that mode. `T18RI` and `T18WRAP` were
validated on the RAM ANSDMP and on the temporary `-DANSI_TEST` TELNET ROM.

`T19CSR`-`T24WRAP` were validated on the RAM ANSDMP in openMSX on 2026-12-11.

`T25UL`-`T30DBLNK` were validated on the RAM ANSDMP in openMSX on 2026-12-11.
`P06UL` and `P07ULBLK` are the decoration performance workloads; they are
generated from `P04ART` and `P05BLINK` by adding SGR `4` to every line.
`P07ULBLK.ANS` is the 8.3 form of the underline+blink name.
Run `T23TABS` with `t` for custom tabs and with `n` for fixed tabs; run
`T24WRAP` with the default deferred wrap. `T21CSR` exposed the original
bottom-to-top region-copy bug; the fixed builds repeat the correct rows. The
left 16-pixel border may show cosmetic artifacts after region copies; the 80x25
text area is correct.

Batch A implements `T09BRFG`, `T09BRBG`, `T13CURS`, and `T14STR`; those were
reported fine from `SDCC/BIN/A-after-a`. Batch B implements `T07RVS`; re-test
`SDCC/BIN/B-after-b` together with `T01COLOR` and `T07SGR`.

`T01COLOR` and `T07SGR` reset before their reverse swatches, so the cyan label
colour no longer leaks into the reversed block. Their `SGR 0` swatch uses bold
yellow on blue: ANSI bright red is palette 9 `#FF5555`, which can read as pink
or magenta against blue, and bright green `#55FF55` can read as cyan when the
screen is scaled. That is palette-correct ANSI behaviour, not a fault.

Batch C (`SDCC/BIN/C-after-blink`) is the remaining functional regression: 17 tests
covering the final colour check, corrected `T03BDL0`/`T05BIG`, erase/edit/scroll,
low-ASCII/FF handling, the wrap baseline, and the blink-cursor restore check.
Batch P (`SDCC/BIN/P-after-blink`) contains `P01ART`-`P05BLINK` for tick measurements.

While blink is active the shadow page uses the full 64 KB page 1, including the
sprite-table area. Sprites are disabled for that period; when the last blink row
disappears, `V9938_InitCursor` and the cursor position restore bring the sprite
cursor back. Cursor-visible-during-blink is a known limitation of this version.

## Performance baseline files

These are for **relative** before/after comparison only. Use the same machine/emulator and speed, run each file before and after library changes, and record the reported VDP ticks.

| File | Workload |
|---|---|
| `P01ART.ANS` | Dense static 80x25 colour art, many SGR changes, HMMC-heavy |
| `P02SCRL.ANS` | 200 coloured lines with CRLF; scroll/LF-heavy |
| `P03CMD.ANS` | 20 iterations of clear, draw, IL/DL/ICH/DCH/ECH/SU/SD; command-heavy |
| `P04ART.ANS` | 10 screens of scrolling colour art; mixed art + scroll |
| `P05BLINK.ANS` | Same as P04ART with every art line blinking; final title also blinks; blink worst case |

Record results in `PERF_BASELINE.MD`.

## Screenshots

`SDCC/MSX2ANSI/IMAGESTESTSA/` currently contains the old v1.7 side-by-side baselines supplied by the user. Re-capture them after the new parser build is validated; the old images still show the original bugs (T08D20/T08FTRU/T08ECPR crashes, wrong EL/SU/SD, etc.).

## Scope notes

- Target is ANSI-BBS 16 colours, 80x25, CP437. ncurses and 24-bit colour are **not** supported or advertised.
- Extended-colour tests only verify that `38/48` sub-parameters are ignored safely; they are not a request for 24-bit support.
- VT100-only features (IND/HTS/RI/NEL, scroll regions, DECSCUSR) remain out of scope. `?25h`/`?25l` cursor visibility and OSC/DCS/APC/PM payload consumption are now supported; the strings themselves are discarded, not interpreted.
