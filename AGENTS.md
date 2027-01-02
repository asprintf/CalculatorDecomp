# AGENTS.md — CalculatorDecomp

Byte-matching decompilation of the **TI-Nspire CX II** firmware: the boot ROM (`btrom.img.tns`, complete) and the boot loader 6.20.7 (`bootloader.img`, in progress).

## Images
- `tools/target.py` describes both. Tools use the boot ROM unless `TARGET=bootloader` is set.
- **Boot loader:** `rom/bootloader.bin`, unpacked with `make unpack IMG=path/to/bootloader.img` from TI's OS update 6.4.0.74. 643,568 bytes at `0x11200000`, code up to `0x1127E638`.
- Its lists are in `decomp/bootloader/`, its progress files in `docs/progress/bootloader/`. Boot ROM files stay where they are: `tools/progress_history.py` reads old commits by path.
- Code that both images have is in `src/<folder>/` and must match both. If the boot loader's version of a function is nearly the same, keep one copy there with a small `#ifdef BOOTLOADER` around the lines, constants or struct fields that differ.
- `src/bootloader/<folder>/` is for code only the boot loader has, and for functions that were really rewritten (an `#ifdef` would hold two whole functions). A definition there wins over the shared one.
- A boot loader function counts only after it was compared with the boot loader itself.
- Shared `.S` files give both addresses in their first line (`BASE: ... SIZE: ... LOADER: ...`) and use `.ifdef BOOTLOADER` for what differs; `TARGET=bootloader python3 tools/match_s.py rom/bootloader.bin` checks them.
- `tests/loadertest.py` needs no cases per function: it makes up inputs, stubs the calls and compares both sides. It covers `src/bootloader/` and every shared file with an `#ifdef BOOTLOADER`. zlib's `inflate` and its helpers run on real packed data instead, and the zip reader and ZIPFS on real zip files as well (`tests/loader_zlib.py`). LOGFS and the NAND devices also run on a simulated NAND, and on the LOGFS of a real flash if there is a dump in `rom/flash.img` (`tests/loader_logfs.py`). The core of Nucleus FILE also runs under the boot loader's own FAT code on made-up FAT12, FAT16 and FAT32 disks (`tests/loader_file.py`).

## Boot ROM & Compiler
- **Boot ROM image:** `rom/btrom.img.tns` (512 KB, two identical 256 KB halves; real size is `0x40000` bytes at base `0x00000000`, ARM926EJ-S, ARMv5TE, little-endian, ARM mode)
- **SRAM globals:** `0xA402xxxx` (internal SRAM at `0xA4000000`, size `0x40000`)
- **Compiler:** `arm-none-eabi-gcc (Sourcery G++ Lite 2009q3-68) 4.4.1` (default ARMv4T `libgcc.a`, no `CLZ` instructions; bundled `gas 2.19.51` keeps `ldmfd sp!, {pc}` as `0xE8BD8000`)
- **Baseline flags (`tools/build.py`):**
  ```text
  -O2 -funroll-loops --param max-unroll-times=2 -mcpu=arm926ej-s -mabi=aapcs -mfloat-abi=soft -marm -fomit-frame-pointer -fno-strict-aliasing -fno-inline-small-functions -fno-builtin -ffreestanding -nostdlib -Wall
  ```
- **Per-file flags:** the `/* CFLAGS: ... */` line at the top of a `.c` file replaces the default `-O2 -funroll-loops --param max-unroll-times=2`. Only the lines below are in use; if a function seems to need another flag, the C is wrong (usually a wrong type or a split expression).
  - Most of `boot/`, `drivers/`, `platform/`, `startup/`: `-Os -fstack-protector`
  - `nucleus/` and `libc/`: `-O2`
  - `crypto/`: `-Os`, without the stack protector
  - `bootloader/zlib/`: `-Os -fno-inline`. These are the original zlib 1.2.3 files: never edit them beyond the two lines at the top.
  - `boot/fatal_err.c`: `-O2 -fno-omit-frame-pointer -mapcs-frame`, the only code with APCS frames
- **Layout of `src/`:** `startup/` (vectors, MMU), `drivers/` (one file per driver, `*_client.c` for the calls into it), `platform/` (interrupt controller, model, board, tables), `nucleus/`, `boot/` (boot flow, update, TLV, keypad), `libc/`, `crypto/`. Files follow ROM order: put a function in the file that owns its address range. Headers are included by name alone.
- See `docs/NOTES.md` for `libgcc.a` proof, subsystem anchors, and the CX II MMIO map.

## Commands
```sh
make match        # compile src/*.c with GCC 4.4.1, compare vs ROM, write docs/progress/match.json
make match-rom    # link every function, table and string at its ROM address, compare all 256 KB
make rom          # build out/rom/btrom.img.tns (key bytes come from your ROM; KEYS=image adds the 3DES key block)
make match-loader # compare src/ with the boot loader, write docs/progress/bootloader/match.json
make test-loader  # run the boot loader's own and #ifdef BOOTLOADER code against the boot loader on made-up inputs
make match-lib    # byte-check all 7 libgcc.a objects (3,256 / 3,256 bytes)
make test         # link out/test.elf and run Unicorn differential tests + deterministic fuzzing (.venv/bin/python)
FAST=1 make test  # smoke cases only (no fuzz) — OK while iterating, NOT sufficient before a commit
make progress     # regenerate CHECKLIST.md and docs/progress/* for both images
make clean        # remove out/
```
Environment variables: `ROM` (default `rom/btrom.img.tns`), `PYTHON` (default `.venv/bin/python`), `GCC441_BIN` (default `toolchain/arm-2009q3/bin`).

## Workflow for Adding Functions
1. Pick functions from `decomp/funcs.txt` / `CHECKLIST.md` (and cross-check `docs/NOTES.md` for subsystem/MMIO names).
2. Write clean C in `src/<folder>/<module>.c`. Each module has its own header with the same name (`drivers/gpio.c` and `drivers/gpio.h`); `libc/`, `crypto/` and `nucleus/` share `libc.h`, `ncs.h`/`ncs_bn.h` and `nucleus.h`/`nu_internal.h`, and assembly functions are in `startup/startup.h`. Include the headers of the modules you call instead of repeating `extern` prototypes across `.c` files; add new prototypes to the defining module's header (and keep global declarations matching `decomp/data_syms.tsv`).
3. Name functions, fields and globals after what they do. Use an address, offset or command number in a name only if the purpose is really unknown.
4. Register new symbols in `decomp/names.tsv` (and new SRAM/MMIO globals in `decomp/data_syms.tsv`).
5. Add Unicorn differential test cases to `tests/difftest.py` (use `ROM_BASE + 0x...` so `tools/progress.py` marks them tested).
6. New string literals or moved strings: run `python3 tools/link_rom.py --rom rom/btrom.img.tns --update-strings` to refresh `decomp/strings.tsv` (generated, never hand-edit).
7. Run `make match && make match-rom && make match-loader && make test && make test-loader && make progress` before committing. Use the full `make test` (with fuzz, ~20-30 s) — `FAST=1` is only for quick iteration and must never be the last test run before a commit.

## Hard Rules
- **Prefer headers over duplicate `extern`s:** never copy-paste `extern` function prototypes across `.c` files when a header exists or multiple TUs call the symbol; mismatched return/parameter types break GCC 4.4.1 byte-matching silently.
- **Never commit** ROM dumps (`rom/`, `*.img*`, `*.bin`), IDA databases/logs, or raw mechanical decompiler output (`ida_export/`).
- **Never commit** the decryption keys themselves (the key bytes). Key offsets and tools that copy keys from a user's own dump, such as `tools/inject_keys.py`, are fine. Users must supply their own dump.
- **Never use** conventional commit prefixes (`feat:`, `chore:`, `fix:`, etc.) — write plain, descriptive commit messages.
- **Nucleus PLUS v1.15:** this is **not** a clean-room project (earlier work consulted real Nucleus PLUS v1.14 source), so never describe it as one in code, docs, or commit messages. Still do not paste proprietary Nucleus source code into the repo.
- Keep `tools/progress.py` / `docs/progress/*` / `CHECKLIST.md` generated — never hand-edit them.
