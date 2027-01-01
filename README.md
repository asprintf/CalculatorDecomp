# CalculatorDecomp

Byte-matching decompilation of the **TI-Nspire CX II** boot ROM (`btrom.img.tns`).

- **Target:** ARM926EJ-S (ARMv5TE), base `0x00000000`, SRAM `0xa402xxxx`, little-endian ARM mode
- **Image:** 512 KB (two identical 256 KB halves)
- **Compiler:** `arm-none-eabi-gcc (Sourcery G++ Lite 2009q3-68) 4.4.1` (see [docs/NOTES.md](docs/NOTES.md))
- **Flags:** `-O2 -funroll-loops --param max-unroll-times=2 -mcpu=arm926ej-s -mabi=aapcs -mfloat-abi=soft -marm -fomit-frame-pointer -fno-strict-aliasing -fno-inline-small-functions -fno-builtin`
- **This repository does not contain the ROM.** Supply your own dump in `rom/btrom.img.tns` (ignored by git).

## Progress

![functions](docs/progress/badge.svg) ![code bytes](docs/progress/badge-bytes.svg) ![GCC byte match](docs/progress/badge-match.svg) ![last 7 days](docs/progress/badge-week.svg)

![progress](docs/progress/progress.svg)

[Per-function checklist](CHECKLIST.md) | [History](docs/progress/history.md)

![history](docs/progress/history.svg)

Everything above is generated from the repository itself, never edited by hand:
```sh
python3 tools/progress.py --checklist CHECKLIST.md   # counts, bar, badges, checklist
python3 tools/progress_history.py --worktree         # one point per UTC day, read from git, plus the current tree
```

## Layout
- `src/`               C and assembly, sorted into `startup/ drivers/ platform/ nucleus/ boot/ libc/ crypto/`
- `decomp/funcs.txt`   function address / mode / size list
- `decomp/names.tsv`   identified function names + evidence
- `decomp/data_syms.tsv`, `decomp/strings.tsv` addresses of globals and string literals
- `docs/NOTES.md`      compiler identification, `libgcc` proof, memory map
- `docs/progress/`     generated SVGs, JSON, and history
- `tools/link_rom.py`  links the full image at the original addresses (`make rom`, `make match-rom`)
- `tools/export_ida.py` IDAPython 9.x export script (supports GUI and headless `idat`)
- `tools/progress.py`  progress tracker & SVG treemap generator
- `tools/progress_history.py` git-history progress chart generator
