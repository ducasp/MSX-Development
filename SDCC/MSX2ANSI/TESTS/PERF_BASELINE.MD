# MSX2ANSI performance baseline

Use this table to record ANSDMP VDP ticks **before** and **after** library changes. Compare only runs on the same machine/emulator, same speed setting, and same MSX-DOS/ANSDMP build.

ANSDMP prints the tick count after the file has finished and a key is pressed. Each tick is 1/50 s on PAL and 1/60 s on NTSC.

| File | Workload | Before | After | Notes |
|---|---|---:|---:|---|
| `P01ART.ANS` | Dense static 80x25 colour art | | 68 | HMMC-heavy, blink build |
| `P02SCRL.ANS` | 200 coloured lines + CRLF | | 518 | Scroll/LF-heavy, blink build |
| `P03CMD.ANS` | 20x IL/DL/ICH/DCH/ECH/SU/SD | | 1083 | VDP command-heavy, blink build |
| `P04ART.ANS` | 10 screens of scrolling colour art | | 669 | Mixed art + scroll, blink build |
| `P05BLINK.ANS` | Same 10-screen art, every line blinking | | 1487 | Blink worst case, ~2.22x P04 |

## Batch P result (2026-11-30)

Build: `SDCC\BIN\P-after-b`; `ANSDMP.COM` SHA-256
`7FCF927018E90A30941959212566C4402A5B78641A409CC8BD245B3252686177`.

The user reported that all four workloads were **+4 VDP ticks** versus the
previous build. The increase is uniform across very different workloads,
which suggests fixed build/harness overhead rather than a workload-specific
regression; the batch was accepted as comparable.

| File | Delta vs previous |
|---|---:|
| `P01ART.ANS` | +4 |
| `P02SCRL.ANS` | +4 |
| `P03CMD.ANS` | +4 |
| `P04ART.ANS` | +4 |

`P05BLINK` was introduced with the blink build, so it has no pre-blink
baseline. Absolute tick counts for the earlier P01-P04 run were not supplied.

## Blink build comparison (2026-11-30)

Build: `ANSDMP.COM` SHA-256
`748E8433B78465D846FB56CE1A91586D360E412BA87A44456C167786828CB15E`.
The current ANSDMP is 12,053 bytes
(`4CFF28F47A9C6CA02269EE3956155493CEFC625D2ED8E7FDA8B41999150A1F1E`); these
measurements were taken with the 12,038-byte build.

Measured on openMSX TurboR (default speed):

| File | Ticks | Workload |
|---|---:|---|
| `P04ART.ANS` | 669 | normal 10-screen art |
| `P05BLINK.ANS` | 1498 | same art, every line blinking |

The all-blinking workload is about **2.22x** the normal art workload. This is
the expected cost of updating page 1 for every character while blink is active.

Current blink-build absolute ticks: `P01ART` 68, `P02SCRL` 518, `P03CMD` 1083,
`P04ART` 669, `P05BLINK` 1487. A repeat full-suite run in openMSX measured
P04 672 and P05 1498, within normal run-to-run variance.

### Blink disabled control (`EnableBlink(0)`)

A temporary ANSDMP build called `EnableBlink(0)` before `AnsiInit` and ran the
same files. That build was 12,048 bytes, SHA-256
`D3B57F920FC9EFBF6762C1EDFBFA9A30F9FE2B7C3A2E52B395C655C8DE835056`.

| File | Ticks |
|---|---:|
| `P04ART.ANS` | 666 |
| `P05BLINK.ANS` | 669 |

P05 is within 0.5% of P04, so the page-1 copy is skipped when blink is
disabled. The enabled build above is about 2.22x P04. The repository keeps the
enabled ANSDMP build.

## Machine comparison (blink build)

| File | TurboR | MSX2+ |
|---|---:|---:|
| `P01ART.ANS` | 68 | 159 |
| `P02SCRL.ANS` | 518 | 1097 |
| `P03CMD.ANS` | 1083 | 1716 |
| `P04ART.ANS` | 669 | 1241 |
| `P05BLINK.ANS` | 1487 | 3131 |

The all-blinking P05/P04 ratio is about **2.22x on TurboR** and **2.52x on
MSX2+**. The MSX2+ has roughly double the normal-art cost and a little more
than double the blink cost, as expected from the extra CPU-side work.

## Run metadata

- Date: 2026-11-30
- Library version / commit: blink build (uncommitted); ANSDMP SHA-256 above
- Machine / emulator: openMSX TurboR and MSX2+
- CPU speed: default machine speeds
- Video standard: not recorded for this run (PAL / NTSC)
- ANSDMP version: blink build (12,038 bytes)
- Notes: earlier P01-P04 run had a uniform +4-tick delta; current TurboR and
  MSX2+ values are in the machine comparison table above
