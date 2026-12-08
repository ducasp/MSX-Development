# HOW TO BUILD USING LINUX

The Makefile is a starting point, but the tested build is the Windows script
below. It needs SDCC 4.1.0 and the old Fusion-C ABI. If you build on Linux, use
the same steps and adjust the paths. Do not use SDCC 4.5 with the current
Fusion-C and ASMLIB libraries.

# HOW TO BUILD USING WINDOWS

## What you need

- Fusion-C installed at `C:\fusion-c\fusion-c`. Use the same Fusion-C package
  you use for the other UNAPI applications. The official package is available
  from EBSoft:
  http://www.ebsoft.fr/shop/en/home/66-fusion-c.html

- SDCC 4.1.0 installed side by side, for example at `C:\SDCC\4.1.0`. The
  Windows builds are available from SourceForge:
  https://sourceforge.net/projects/sdcc/files/sdcc-win64/4.1.0/

- The modified 4.1.0 `z80.lib` from Fusion-C:
  `C:\fusion-c\Tools\_SDCC modified original lib\Windows\z80.lib`

  This file is part of the Fusion-C tools. It contains the old-ABI `_itoa.rel`
  and `_ltoa.rel` helpers that Fusion-C's `printf` expects when building with
  SDCC 4.1.0.

- `hex2bin` at `C:\fusion-c\hex2bin.exe`. It is included with Fusion-C.

- Konamiman's ASM.LIB (`asm.lib` and `asm.h`) in Fusion-C's `lib` and `header`
  folders:
  https://www.konamiman.com/msx/sdcc/asmlib.zip

CHKSSH does **not** use MSX2ANSI. You do not need `msx2ansi.lib` or
`msx2ansi.h` for this program.

The source includes `../../fusion-c/header`. When building from the
repository, the script creates a temporary `UNAPI\fusion-c` junction pointing
to `C:\fusion-c\fusion-c`.

## Build

From `UNAPI\CHKSSH` run:

```powershell
powershell -ExecutionPolicy Bypass -File .\BUILD_CHKSSH_410.PS1
```

The script writes `bin\Release\chkssh.com` and copies it to
`C:\fusion-c\dsk`. It creates the junction for the build and removes it
afterward.

## What the script does

1. Compiles `chkssh.c` and `UnapiHelper.c` with SDCC 4.1.0. The code uses the
   old stack ABI; do not compile it with SDCC 4.5's default ABI.

2. Extracts the two old-ABI number helpers from the modified `z80.lib`:

   ```powershell
   C:\SDCC\4.1.0\bin\sdar.exe -x "C:\fusion-c\Tools\_SDCC modified original lib\Windows\z80.lib" _itoa.rel _ltoa.rel
   ```

   Run this in the build folder, or use the script, which extracts into its
   temporary build directory. Fusion-C's `printf` expects `_itoa` and `_ltoa`.
   SDCC 4.1.0's stock library names the newer helpers differently, so these
   two files are linked last.

3. Links the program with:
   - `crt0_msxdos_advanced.rel`
   - `fusion.lib`
   - `asm.lib`
   - the two object files
   - `_itoa.rel` and `_ltoa.rel`

4. Runs `hex2bin -e com` on the linked IHX and copies the result.

The link may print sdcccall warnings because these libraries use the old ABI.
Undefined globals or link errors still stop the build.

## Code::Blocks

The project file is kept for editing and debugging. It is not the tested build
path. If you use it, point the compiler to SDCC 4.1.0, make sure the Fusion-C
and ASM.LIB files are current, and add the extracted `_itoa.rel`/`_ltoa.rel`
to the linker. Without those helpers, Fusion-C's `printf` may fail to link
with SDCC 4.1.0.
