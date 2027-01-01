# TI-Nspire CX II BootROM reconstruction -- shortcuts for tools/.
#
#   make              compile src/*.c with GCC 4.4.1 (Sourcery 2009q3-68) to $(OUT)/
#   make test         link test ELF and run Unicorn differential tests against the ROM
#   make match        per-function byte match of src/*.c against the ROM
#   make match-s      byte-for-byte check of src/*.S against the ROM
#   make match-lib    byte check of the ROM's libgcc objects against libgcc.a
#   make progress     regenerate badges, charts, checklist and history
#   make toolchain    download & trim GCC 4.4.1 into toolchain/ (gitignored)
#   make clean
#
# Variables:
#   ROM         path to your own btrom.img.tns dump (default rom/btrom.img.tns; first 256 KB used)
#   PYTHON      python interpreter with unicorn (default .venv/bin/python)
#   GCC441_BIN  directory containing arm-none-eabi-gcc 4.4.1 (default toolchain/arm-2009q3/bin)

ROM    ?= rom/btrom.img.tns
PYTHON ?= .venv/bin/python
OUT    ?= out

.PHONY: all build test match match-s match-lib progress toolchain clean check-rom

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

progress:
	python3 tools/progress.py --checklist CHECKLIST.md
	python3 tools/progress_history.py --worktree
	python3 tools/match_table.py

toolchain:
	python3 tools/setup_toolchain.py

clean:
	rm -rf $(OUT)
