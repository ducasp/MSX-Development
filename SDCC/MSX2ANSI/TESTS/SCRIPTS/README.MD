# MSX2ANSI test scripts

These scripts prepare **manual** ANSDMP test runs. They do not start or drive
openMSX. You copy the generated `SDCC\BIN\<batch>-<label>` folder to the MSX,
run the tests, and record the results.

Use the `openMSXDebug` skill only when a failure needs emulator-level triage.

## Files

- `check_ans.ps1` — validates 8.3 names, no NUL bytes, non-empty files, and the
  expected test count.
- `snapshot_build.ps1` — archives the current `ANSDMP.COM` and libraries under
  `TESTS\RESULTS\<label>\build`, with a SHA-256 manifest.
- `prepare_batch.ps1` — copies a selected test batch and `ANSDMP.COM` to
  `SDCC\BIN\<batch>-<label>`, and generates `RUN.md` and `results.csv`.
- `run_phase.ps1` — convenience wrapper that runs check, snapshot, and prepare.
- `compare_results.py` — compares before/after `results.csv` and optional
  screenshot folders.

## Baseline (current build)

The suite now has **73** `.ANS` files: 66 functional/scroll/blink/ACS/
decoration tests and 7 performance workloads (`P01ART`-`P07ULBLK`). The
already-run existing baseline is:

```text
SDCC\BIN\BASELINE-baseline\
```

The five new tests have their own current-build baseline bundle:

```powershell
.\check_ans.ps1 -TestsDir .. -ExpectedCount 73
.\prepare_batch.ps1 -Batch NEW -Label baseline
```

This creates:

```text
SDCC\BIN\NEW-baseline\
  ANSDMP.COM
  T09BRFG.ANS
  T09BRBG.ANS
  T13CURS.ANS
  T07RVS.ANS
  T14STR.ANS
  RUN.md
  results.csv
```

Copy the **contents** of that folder to `A:\TESTS`, run each test with
`ANSDMP <TEST>.ANS`, and fill `results.csv` (or report PASS/FAIL and ticks
directly).

## Before/after a feature batch

1. Prepare the current build:

```powershell
.\run_phase.ps1 -Batch A -Label before-a
```

2. Copy `SDCC\BIN\A-before-a` to the MSX, run the listed tests, and fill
   `results.csv`.
3. Apply the code changes and rebuild `ANSDMP.COM`.
4. Prepare the new build:

```powershell
.\run_phase.ps1 -Batch A -Label after-a
```

5. Run the same tests and fill the new `results.csv`.
6. Compare the result folders:

```powershell
python .\compare_results.py ..\..\..\BIN\A-before-a ..\..\..\BIN\A-after-a --report ..\..\RESULTS\A-comparison.md
```

The comparison script also compares `screenshots\<test>.png` or
`<test>.png` if you provide them. Screenshots are optional; send only the ones
needed for an unexpected visual result.

## Batch definitions

- `BASELINE` — all current `.ANS` files.
- `NEW` — only the five new tests (`T09BRFG`, `T09BRBG`, `T13CURS`, `T07RVS`, `T14STR`).
- `A` — bright SGR, cursor visibility, and small parser checks.
- `B` — reverse-video colour semantics.
- `C` - remaining functional regression: colour/reset closure, corrected BDL/BIG tests, erase/edit/scroll/control, wrap baseline, and blink cursor restore.
- `D` - underline/strike-through, double underline, scroll/edit interaction, blink decoration, and the P06UL/P07ULBLK workloads.
- `P` - performance baselines (`P01ART`-`P07ULBLK`).

New test names that are not present are skipped until their `.ANS` files exist.

## Notes

- `ANSDMP` leaves the result in SCREEN 7 until a key is pressed; the tick count
  appears after the key and it returns to MSX-DOS.
- `T06DED2`, `T11FF`, and `T11LOW` are intentional/format-specific differences.
- `T08B16` needs the TELNET callback test for full validation.
- Performance files (`P01ART`-`P07ULBLK`) record tick counts as before/after data.
