# The built-in backtracks are generated on the FM-1 (M18)

Until 0.17.0 the 42 built-in backtracks were stored, packed, in the firmware. From 0.18.0 the FM-1 **makes** each one from
its row of `tools/backtracks.tsv`, byte for byte the file `fm1song` compiles from `songs/backtracks/<slug>/`.

| piece | what |
|---|---|
| `tools/backtracks.tsv` | the one table: number, name, verse numerals, chorus numerals, mode |
| `tools/backtracks.py` | writes `songs/backtracks/` from it (the website, `fm1song send`) |
| `tools/bt_pack.py` | at every build: packs the table into `bt_gen.h` (about 20 B a row, with the CRC-32), then runs the check |
| `firmware/app/btgen.c` | the generator: plain C99, no platform calls |
| `tools/btgen_test.c` / `.sh` | every row generated on the laptop (ASan + UBSan) and compared with the compiled file |

## How to add or change a backtrack

1. Edit `tools/backtracks.tsv` (numbers run 1, 2, 3 ... with no gaps; names at most 15 characters).
2. `.venv/bin/python -I tools/backtracks.py` (writes the folder), and add a new folder to `songs/library.txt`, in order.
3. Build. Both paths follow from the table; the build fails if the generated file differs from the compiled one.

## When the build fails here

The compiled files are the truth: **fix `btgen.c`, never the expected files.** A change to the compiler (`tools/fm1song`) that
changes a backtrack's bytes needs the same change in `btgen.c`.

The generator does only what `kind: backtrack` uses: chords one a bar, major / minor numerals with `b`, the extensions
`maj7`, `7`, `7b5`, `6`; 4/4, 100 BPM, style POP, the fixed forms of `backtracks.py`. A new extension or mode needs both.
`bt_pack.py` refuses a numeral it does not know, a verse over 12 chords and a chorus over 8.

A backtrack a user sent to the song store with the same slug replaces the built-in one, as before.
