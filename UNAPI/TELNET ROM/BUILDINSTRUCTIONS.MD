# HOW TO BUILD USING LINUX

Should be possible as Danilo Angelo Templates should work with it. But I do not use it and have
no idea or will to test it on Linux, feel free to use https://github.com/DamnedAngel/MSX-Templates-for-VisualStudio
for Linux to try making it :)

# HOW TO BUILD USING WINDOWS

My setup to build is:

- Windows PC
- Visual Studio Community Edition
- SDCC 4.5.0 stable released
- Danilo Angelo MSX Templates for VisualStudio ( https://github.com/DamnedAngel/MSX-Templates-for-VisualStudio )

***LIBRARIES***

The following libraries and their headers are included:

	- Konamiman's ASM.LIB ( https://www.konamiman.com/msx/sdcc/asmlib.zip ), header slightly modified due to this
      library using old SDCC calling convetion
	- Oduvaldo & Tobias Keizer MSX2ANSI.LIB ( https://github.com/ducasp/MSX-Development/tree/master/SDCC/MSX2ANSI ),
      a specific version to be used in ROMs was made and used

***CURRENT BUILD NOTES (2026-12)***

- Tested with SDCC 4.5.0 and SDCCCALL=1.
- Build command, from `SOURCE\Telnet`, with SDCC 4.5.0 first on `PATH`:
  `python .\Make\make.py Release clean all`
- make.py finds hex2bin in PATH, then at C:\fusion-c\hex2bin.exe. Set the
  HEX2BIN environment variable to override the location.
- The MSX2ANSI ROM library copies a 381-byte data block to 0xC002. The
  TELNET ROM reserves 410 bytes (`btReservedMemory[410]`, `0xC002`-`0xC19B`)
  and calls `EnableBlink(1)` before `AnsiInit()`. Fixed state after the copy:
  `BlinkEnabled` `0xC17F`, ACS `0xC180`-`0xC183`, `WrapPending`/`WrapMode`
  `0xC184`/`0xC185`, `ScrollTop`/`ScrollBottom` `0xC186`/`0xC187`,
  `AutoWrap` `0xC188`, `CustomTabs` `0xC189`, `TabStops` `0xC18A`-`0xC193`,
  `TextDecor` `0xC194`. `AnsiInit` initializes all of them. The TERM=linux scroll/tab code no longer
  fits the 16KB layout; v2.03 is a 32KB ROM at `0x4000`-`0xBFFF` with
  `SET_PAGE_2 _ON`. The current code ends near `0x8590`, leaving page 2 mapped
  for the remaining code and data.
- The Z80 linker warns when the new-ABI C objects are linked with the
  marker-less `asm.lib`. `make.py` now tolerates only those conflict warnings
  when the IHX is produced; undefined globals and real linker errors still
  fail the build.
- `UnapiHelper.c` provides a compact `sprintf` for `%s`, `%u`, `%d`/`%i`,
  `%x`, `%c` and `%%`. It replaces SDCC's `sprintf`/`printf_large`, which is
  too large for the 16 KB ROM now that MSX2ANSI includes blink support.
- `make.py` runs `hex2bin` without `-l` and pads the result to `ROM_SIZE`.
  `hex2bin -l` starts its range at address 0, which drops the `AB` header at
  0x4000 and produces an invalid ROM. If a ROM image exceeds `ROM_SIZE`,
  `make.py` fails instead of silently trimming it.
- For a UNAPI-free ANSI test ROM, add `-DANSI_TEST` to
  `COMPILER_EXTRA_DIRECTIVES` and rebuild. `telnetrom.c` then uses a test
  `main` that dumps the v2.03 banner, ruler, space field, colours,
  attributes, ASCII map, the G0/G1 ACS box tests, and the SGR 10/11 ACS
  font-selection tests, then loops.
