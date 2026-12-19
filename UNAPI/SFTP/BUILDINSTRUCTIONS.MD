# How to build SFTP.COM

SFTP.COM is built with SDCC 4.1.0 and the old Fusion-C ABI. Do not build it
with SDCC 4.5's default `sdcccall(1)` ABI unless the Fusion-C and ASMLIB
libraries are also replaced.

## What you need

- Fusion-C installed at `C:\fusion-c\fusion-c`.
- SDCC 4.1.0 installed at `C:\SDCC\4.1.0`.
- `hex2bin` at `C:\fusion-c\hex2bin.exe`.
- Konamiman's ASM.LIB (`asm.lib` and `asm.h`) in Fusion-C's `lib` and `header`
  folders.
- A TCP/IP and SSH UNAPI implementation with SFTP support (functions 20-31)
  to run the resulting program. The tested setup uses the rebuilt
  `ESPUNAPI_IO.rom` from `UNAPI_BIOS_CUSTOM_ESP_V2`, SMX WiFi on
  connector `rs232-raw` COM3, and the real ESP32 connected to COM3.

## Build

Run the PowerShell script from `UNAPI\SFTP`:

```powershell
powershell -ExecutionPolicy Bypass -File .\BUILD_SFTP_410.PS1
```

The source includes `../../fusion-c/header`. When building from the repository,
the script creates a temporary `UNAPI\fusion-c` junction pointing to
`C:\fusion-c\fusion-c` and removes it afterward if it created it.

The script writes:

- `bin\Release\sftp.com`
- `bin\Release\sftp.ihx`
- `bin\Release\sftp.map`
- `bin\Release\sftp.noi`

## What the script does

1. Compiles `print.c`, `screen0.c`, `popup.c`, `unapi_sftp.c` and `sftp.c`
   with SDCC 4.1.0 for the Z80 (`--code-loc 0x180 --data-loc 0`,
   `--opt-code-size`, `--allow-unsafe-read`, old ABI).
2. Links the objects with `crt0_msxdos_advanced.rel`, `fusion.lib` and
   `asm.lib`. SFTP has its own `print()` and decimal formatter, so it does not
   link the extracted old-ABI `_itoa.rel`/`_ltoa.rel` helpers.
3. Converts the linked IHX with `hex2bin -e com` and copies the result to
   `bin\Release`.

## Build checks

Check `bin\Release\sftp.map` and `bin\Release\sftp.noi` after changes:

- The current code/data/initialized data ends around `0x84d2`. Fixed page-2
  buffers and UI arrays start at `0x85a0`; code and data may use
  `0x8000`-`0x859f`, leaving 205 bytes before the first fixed buffer.
- Application code/data may use page 1 (`0x4000`-`0x7fff`) and the free low
  part of page 2 below the fixed buffers. All UNAPI buffers passed to SSH or
  TCP/IP UNAPI functions must stay outside page 1 and must not overlap code,
  data, or the MSX-DOS 2 stack.
- `GetOSVersion()` must be called before the first Fusion-C DOS/file helper.
- Do not use SDCC inline-asm decimal literals for VDP ports; write
  `#0x99`/`#0x98`, not `#99`/`#98`.

## Memory layout

Fixed page-2 storage used by `SFTP.COM`:

- `0x85A0`: transfer/READDIR/SFTP file OPEN/DNS/SSH_OPEN/fingerprint buffer
  (2048 bytes, ends at `0x8DA0`)
- `0x8DA0`: remote path (256 bytes)
- `0x8EA0`: local display path (80 bytes)
- `0x8EF0`: remote entries (64 x 137 bytes)
- `0xB130`: local entries (64 x 21 bytes)
- `0xB670`: remote history paths (4 x 256 bytes)
- `0xBA70`-`0xBFFA`: relocated UI, connection, work arrays and UNAPI
  descriptors (`0xBFC0`, `0xBFD8`, `0xBFF0`)

There is no separate SSH_OPEN parameter block or DNS host buffer: DNS
resolution, SSH_OPEN parameters and fingerprint, SFTP file OPEN parameters
and transfer data reuse the transfer buffer at non-overlapping times.
Delete/transfer paths use the transfer buffer; rename temporarily builds the
old path there and the new path in the remote path buffer while saving and
restoring the current path on the stack.
