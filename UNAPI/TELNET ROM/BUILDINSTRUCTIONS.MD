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
- make.py finds hex2bin in PATH, then at C:\fusion-c\hex2bin.exe. Set the
  HEX2BIN environment variable to override the location.
- The MSX2ANSI ROM library copies a 381-byte data block to 0xC002. The
  TELNET ROM reserves 390 bytes (`btReservedMemory[390]`) and calls
  `EnableBlink(1)` before `AnsiInit()`. The ACS charset state uses
  `0xC180`-`0xC183`; `WrapPending`/`WrapMode` use `0xC184`/`0xC185`;
  `AnsiInit` initializes all of them. The regular 16KB build still fits
  with the current library; the key profiles, key mapping and wrap toggle
  leave only about 86 bytes free, so check the map after any further change.
- The Z80 linker warns when the new-ABI C objects are linked with the
  marker-less `asm.lib`. `make.py` now tolerates only those conflict warnings
  when the IHX is produced; undefined globals and real linker errors still
  fail the build.
- `UnapiHelper.c` provides a compact `sprintf` for `%s`, `%u`, `%d`/`%i`,
  `%x`, `%c` and `%%`. It replaces SDCC's `sprintf`/`printf_large`, which is
  too large for the 16 KB ROM now that MSX2ANSI includes blink support.
- `make.py` runs `hex2bin` without `-l` and pads the result to `ROM_SIZE`.
  `hex2bin -l` starts its range at address 0, which drops the `AB` header at
  0x8000 and produces an invalid ROM. If a ROM image exceeds `ROM_SIZE`,
  `make.py` fails instead of silently trimming it.
- For a UNAPI-free ANSI test ROM, add `-DANSI_TEST` to
  `COMPILER_EXTRA_DIRECTIVES` and rebuild. `telnetrom.c` then uses a test
  `main` that dumps the v2.02 banner, ruler, space field, colours,
  attributes, ASCII map, the G0/G1 ACS box tests, and the SGR 10/11 ACS
  font-selection tests, then loops.