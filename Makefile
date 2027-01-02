# TI-Nspire CX II boot ROM and boot loader reconstruction -- shortcuts for tools/.
#
#   make              compile src/*.c with GCC 4.4.1 (Sourcery 2009q3-68) to $(OUT)/
#   make test         link test ELF and run Unicorn differential tests against the ROM
#   make match        per-function byte match of src/*.c against the ROM
#   make match-s      byte-for-byte check of src/*.S against the ROM
#   make match-rom    link the full image and compare all 256 KB with the ROM
#   make match-lib    byte check of the ROM's libgcc objects against libgcc.a
#   make rom          build out/rom/btrom.img.tns; ROM supplies the key bytes that are not in the repository
#   make unpack IMG=path/to/bootloader.img   unpack TI's boot loader to rom/bootloader.bin
#   make match-loader   per-function byte match against the boot loader
#   make test-loader    run src/bootloader/ and the boot loader on the same made-up inputs
#   make progress     regenerate badges, charts, checklist and history
#   make toolchain    download & trim GCC 4.4.1 into toolchain/ (gitignored)
#   make clean
#
# Variables:
#   ROM         path to your own btrom.img.tns dump (default rom/btrom.img.tns; first 256 KB used)
#   LOADER      unpacked boot loader (default rom/bootloader.bin)
#   PYTHON      python interpreter with unicorn (default .venv/bin/python)
#   KEYS        optional ROM image to copy the 3DES key block from (make rom only)
#   GCC441_BIN  directory containing arm-none-eabi-gcc 4.4.1 (default toolchain/arm-2009q3/bin)

ROM    ?= rom/btrom.img.tns
LOADER ?= rom/bootloader.bin
PYTHON ?= .venv/bin/python
OUT    ?= out

.PHONY: all build test match match-s match-lib match-rom match-loader test-loader unpack rom progress toolchain clean check-rom

all: build

build:
	python3 tools/build.py $(OUT)

test: check-rom
	python3 tools/link_test.py $(OUT)
	$(PYTHON) tests/difftest.py $(ROM) $(OUT)/test.elf

check-rom:
	@test -f "$(ROM)" || { echo "no ROM dump at $(ROM): use make ... ROM=path/to/your/btrom.img.tns"; exit 1; }

match: check-rom
	python3 tools/match_c.py $(ROM) --write -v

match-s: check-rom
	python3 tools/match_s.py $(ROM) -v

match-lib: check-rom
	python3 tools/match_lib.py $(ROM)

match-rom: check-rom
	python3 tools/link_rom.py --rom $(ROM) --check

unpack:
	@test -n "$(IMG)" || { echo "use make unpack IMG=path/to/bootloader.img"; exit 1; }
	python3 tools/unpack_img.py $(IMG) $(LOADER)

match-loader:
	@test -f "$(LOADER)" || { echo "no boot loader at $(LOADER): use make unpack IMG=path/to/bootloader.img"; exit 1; }
	TARGET=bootloader python3 tools/match_c.py $(LOADER) --write

test-loader:
	@test -f "$(LOADER)" || { echo "no boot loader at $(LOADER): use make unpack IMG=path/to/bootloader.img"; exit 1; }
	TARGET=bootloader python3 tools/link_test.py $(OUT)
	$(PYTHON) tests/loadertest.py $(LOADER) $(OUT)/loader/test.elf --write

rom: check-rom
	python3 tools/link_rom.py --rom $(ROM) --mirror $(if $(KEYS),--keys $(KEYS))

progress:
	python3 tools/progress.py --checklist CHECKLIST.md
	python3 tools/progress_history.py --worktree
	python3 tools/match_table.py
	TARGET=bootloader python3 tools/progress.py --checklist docs/progress/bootloader/CHECKLIST.md
	TARGET=bootloader python3 tools/progress_history.py --worktree
	TARGET=bootloader python3 tools/match_table.py

toolchain:
	python3 tools/setup_toolchain.py

clean:
	rm -rf $(OUT)
