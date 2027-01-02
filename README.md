# CalculatorDecomp

Byte-matching decompilation of the **TI-Nspire CX II** firmware, one image at a time.

| Image | What it does | Status |
|---|---|---|
| **Boot ROM** (`btrom.img.tns`, 5.0.0.42) | first code after reset: sets up the hardware, checks and starts the boot loader | done: all 262,144 bytes rebuilt from source and your key tables |
| **Boot loader** (`bootloader.img`, 6.20.7) | display, touchpad, file systems; installs and starts the OS | in progress |

Both images use the same CPU (ARM926EJ-S, ARMv5TE, little-endian, ARM mode), the same compiler and a lot of the same code: about a third of the boot loader's functions come straight from the boot ROM source in `src/`.

- **Compiler:** `arm-none-eabi-gcc (Sourcery G++ Lite 2009q3-68) 4.4.1`, see [docs/NOTES.md](docs/NOTES.md)
- **This repository contains no firmware and no keys.** You supply the images, see [below](#getting-the-images).

## Boot ROM

![functions](docs/progress/badge.svg) ![code bytes](docs/progress/badge-bytes.svg) ![GCC byte match](docs/progress/badge-match.svg)

![progress](docs/progress/progress.svg)

[Per-function checklist](CHECKLIST.md) | [History](docs/progress/history.md)

Loads at `0x00000000`, globals in SRAM at `0xA402xxxx`. The dump is 512 KB: two identical 256 KB halves.

## Boot loader

![functions](docs/progress/bootloader/badge.svg) ![code bytes](docs/progress/bootloader/badge-bytes.svg) ![GCC byte match](docs/progress/bootloader/badge-match.svg) ![last 7 days](docs/progress/bootloader/badge-week.svg)

![progress](docs/progress/bootloader/progress.svg)

[Per-function checklist](docs/progress/bootloader/CHECKLIST.md) | [History](docs/progress/bootloader/history.md)

Loads at `0x11200000` in SDRAM, 643,568 bytes unpacked. A function counts only after its bytes were compared with the boot loader itself, also when its source is shared with the boot ROM.

## Getting the images
| File | Where it comes from |
|---|---|
| `rom/btrom.img.tns` | a dump of your own calculator |
| `rom/bootloader.bin` | TI's CX II OS update 6.4.0.74: open the `.tcc` / `.tco` file as a zip, take `bootloader.img`, run `make unpack IMG=path/to/bootloader.img` |

Everything in `rom/` is ignored by git.

## Building
```sh
make toolchain      # download GCC 4.4.1 into toolchain/
make match          # boot ROM: compare every function
make match-rom      # boot ROM: link the full image and compare all 256 KB
make match-loader   # boot loader: compare every function
make test           # run the boot ROM functions against the dump in an emulator
make progress       # regenerate the charts and checklists; never edit them by hand
```

## Layout
- `src/` C and assembly, sorted into `startup/ drivers/ platform/ nucleus/ boot/ libc/ crypto/`; both images use these files
- `src/bootloader/` code only the boot loader has, and functions that were rewritten for it; small differences are an `#ifdef BOOTLOADER` in the shared file
- `decomp/` function lists, names, globals and strings of the boot ROM; `decomp/bootloader/` the same for the boot loader
- `docs/NOTES.md`, `docs/MMIO.md` compiler identification, memory map, hardware registers
- `docs/progress/` generated charts and data; `docs/progress/bootloader/` for the boot loader
- `tools/target.py` describes the images; most tools take `TARGET=bootloader`
- `tools/match_c.py` compares functions, `tools/link_rom.py` links the full boot ROM
- `tools/find_funcs.py` lists the functions of an image, `tools/carry_names.py` finds boot ROM functions in another image
- `tools/export_ida.py` headless IDA export; `tools/progress.py`, `tools/progress_history.py` charts
