# Technical Notes — TI-Nspire CX II BootROM

## Target
- Image: `btrom.img.tns` (512 KB, two identical 256 KB halves at `0x00000`–`0x3ffff` and `0x40000`–`0x7ffff`)
- Base address: `0x00000000` (ARM926EJ-S, ARMv5TE, little-endian, ARM mode)
- SRAM globals: `0xa402xxxx`
- Build timestamp in ROM (`0x21774`): `Build: 2018/3/2, 14:16:20`
- Embedded RTOS (`0x22248`): `Copyright MGC 2005 - Nucleus PLUS - v. 1.15`

## Compiler
Identified and verified byte-for-byte:

- **Toolchain:** `arm-none-eabi-gcc (Sourcery G++ Lite 2009q3-68) 4.4.1` (Mentor Graphics / CodeSourcery)
  - **Assembler note:** Sourcery `2009q3-68`'s bundled `gas 2.19.51.20090709` natively keeps `ldmfd sp!, {pc}` and `pop {pc}` as `0xE8BD8000` (**56×** in ROM, **0×** `0xE49DF004`), unlike `2010q1+` (`2010q1-188`, `2010.09-51`, `2011.03-42`), which rewrite it to `ldr pc, [sp], #4` (`0xE49DF004`). Note: `gas 2.19.51` segfaults on raw-hex `b`/`bl 0x...` literals, so `.S` files use symbol names.
  - **Indirect calls:** `2009q3-68` emits `mov lr, pc; ldr pc, [rX, #imm]` for memory function pointers (**32×** in ROM) and `blx rX` for register function pointers (**33×** in ROM). Every `2010q1+` release emits `blx` for both.
  - **Cross-version benchmark (identical 9-profile sweep, un-retuned C source):** `2008q3-72` (4.3.2) 287/840, `2009q1-203` (4.3.3) 291/840, **`2009q3-68` (4.4.1) 476/840**, `2009q3-67` (`linux-gnueabi` 4.4.1) 476/840 (identical set), `2010q1-188` (4.4.1) 459/840, AOSP `4.4.3` 390/840, `2010.09-51` (4.5.1) 412/840, `2011.03-42` (4.5.2) 349/840 (436 with 4.5.2-tuned flags), `2011.09-69` (4.6.1) 281/840, `2013.11-24` (4.8.1) 241/840.
  - **Known anomaly:** `0x097A4..0x09814` (`fatal_err.c`) is the only contiguous block in the ROM with APCS frame pointers (`mov ip, sp; stmfd sp!, {..., fp, ip, lr, pc}`); its `sub fp, ip, #4` vs `str r0, [r3]` scheduling matches 4.5.x rather than 4.4.1.
- **Baseline flags:**
  ```text
  -O2 -funroll-loops --param max-unroll-times=2 -mcpu=arm926ej-s -mabi=aapcs -mfloat-abi=soft -marm -fomit-frame-pointer -fno-builtin
  ```
- **Per-component optimization levels observed:**
  - Nucleus PLUS v1.15 (`0x16D2C`–`0x18404`), `libc` (`0x15498`–`0x156F8`), `ctype` (`0x13704`–`0x13760`, `0x157D0`): `-O2 -funroll-loops --param max-unroll-times=2`
  - Driver modules (`nand_geom.c`, `vic.c`, `pmu.c`, `misc_leaf.c`): `-Os`
- **Multilib:** default ARMv4T `libgcc.a` (no `CLZ` instructions anywhere in the ROM)

### `libgcc.a` Byte-for-Byte Verification (3,252 / 3,252 non-relocated bytes)
| Archive member | ROM offset | Size | Non-reloc diff |
|---|---:|---:|---|
| `_udivsi3.o` | `0x135ec` | 276 B | 0 B (only 3-byte `b __aeabi_idiv0` reloc) |
| `_divsi3.o` | `0x1f0a0` | 328 B | 0 B (only 2-byte `b __aeabi_idiv0` reloc) |
| `_arm_addsubdf3.o` | `0x1f1e8` | 1,052 B | 0 B |
| `_arm_muldivdf3.o` | `0x1f604` | 1,180 B | 0 B |
| `_arm_cmpdf2.o` | `0x1faa0` | 324 B | 0 B (only 6 unlinked `bl 0` relocs) |
| `_arm_fixdfsi.o` | `0x1fbe4` | 92 B | 0 B |

### Key C Codegen Matches
- `0x155fc` (`strlen`), `0x153fc` (`memcmp`), `0x157e8` (`reverse_bytes`): 100.0% exact match at plain `-O2` (with `ivopts` enabled)
- `0x15498` (`memset`): unroll-by-2 short, word-splat, align, word-fill, cleanup, and byte-tail loops
- `0x15624` (`strncpy`): exact 8 `strb`s and unroll-by-2 copy + zero-fill loops (73.4%, +4 B)
- `0x010c0`, `0x010d0`, `0x010ec`: exact matches including `rsbs; movcc` logical NOT and redundant `ldrne r3, [pc, #4]` reloads
- `src/drv_clients.c`: 72/73 byte-matched; `src/nucleus/nucleus_init.c`: 24/24 byte-matched

## Rough Memory Map (first 256 KB)
- `0x00000`–`0x0003f`: ARM exception vectors + literal table (`RESET=0x0000b870`, `UNDEF=0x0000bf10`, `SWI=0x0000bf4c`, `PABT=0x0000bf88`, `DABT=0x0000bfc4`, `IRQ=0x00000040`, `FIQ=0x0000bb9c`)
- `0x00040`–`0x00850`: early boot / IRQ / cache init stub
- `0x01000`–`0x1fc3f`: main `.text` (C firmware, Nucleus PLUS v1.15, ASN.1/crypto, `libgcc`)
- `0x1fc40`–`0x1fc6f`: 6 `ldr pc, [pc, #-4]` stubs targeting SRAM `0xa4028xxx`
- `0x1fc70`–`0x203df`: tables / RSA modulus+exponent (`0x203b0`–`0x203df`)
- `0x203e0`–`0x22bff`: `.rodata` / `.data` init image
- `0x23928`–`0x23ae8`: additional code identified by IDA Pro
- `0x25f00`–`0x3ffff`: additional populated region
- `0x40000`–`0x7ffff`: exact byte-for-byte mirror of `0x00000`–`0x3ffff`

## Subsystem Anchors (from `strings.json` xrefs)
- `0x02C7C`: `ISRMGR` (`isrmgr_init`)
- `0x05634`: NAND bad-block list (`nand_print_bad_blocks`)
- `0x075B8`: Aladdin PMU (`../device/pmu/src/pmu.c`, `TI_PMU_wakeupStatus`)
- `0x0883C`: UART TX task (`uart_tx`)
- `0x0D39C`–`0x0FB50`: BootROM main stage (`panic.ldf`, `setShipMode`, Recovery, Fastboot, SDRAM test, NAND check, XMODEM, keypad, battery, power-off, `Build: 2018/3/2, 14:16:20`)
- `0x135EC`: `libgcc` `_udivsi3.o`
- `0x13704`–`0x13760`: `ctype` (`isdigit`, `isxdigit`, `toupper`)
- `0x15494`–`0x157FF`: `libc` (`memcpy_thunk`, `memset`, `strlen`, `strncpy`, `memcpy`) — note: `strlen` matches 100% **with** `ivopts` enabled
- `0x1695C`: `DMA_HISR`
- `0x171F0`: Nucleus PLUS v1.15 banner xref
- `0x19304`–`0x19C50+`: ASN.1 / bignum (`src/ncs_asn1_lib.c`, `src/ncs_a_int.c`)
- `0x1F0A0`–`0x1FC3F`: `libgcc` (`_divsi3.o`, `_arm_addsubdf3.o`, `_arm_muldivdf3.o`, `_arm_cmpdf2.o`, `_arm_fixdfsi.o`)

## Hardware Map Notes (CX II MMIO, from Hackspire)
- `0x00000000` / `0xA0000000`: Boot1 ROM (mirrored)
- `0x10000000`: SDRAM (64 MiB, FTDDR3030 @ `0x90120000`)
- `0x90000000`: GPIO
- `0x90010000` / `0x900C0000` / `0x900D0000`: Timers (SP804 + speed ctrl @ `+0x80`)
- `0x90020000` / `0x90070000`: PL011 UART 1 / 2
- `0x90030000`: Fastboot RAM (4 KiB, persists across reboot)
- `0x90040000` / `0x90080000`: FTSSP010 SPI (LCD / cradle EEPROM)
- `0x90050000`: DesignWare I2C (touchpad)
- `0x90060000`: SP805 Watchdog
- `0x90090000`: RTC (PL031-like)
- `0x900A0000`: Miscellaneous (model ID `0x202` on CX II)
- `0x900B0000`: FTADCC010 ADC
- `0x900E0000`: Keypad controller
- `0x90130000`: LCD backlight
- `0x90140000`: Aladdin PMU (`+0x000` wakeup W1C, `+0x020` ctrl bit 1=sleep/reset, `+0x030` clk/irq, `+0x050` periph disable, `+0x060` dis2, `+0x0C4` unk W, `+0x800..0x804` unk R/W, `+0x808..0x80C` efuse R)
- `0xA4000000`: Internal SRAM (0x40000 B)
- `0xA8000000`: Magic VRAM (0x25800 B, rotated framebuffer)
- `0xAC000000`: SDIO controller
- `0xB0000000` / `0xB4000000`: FOTG210 USB OTG (top / bottom)
- `0xB8000000`: FTSPI020 SPI NAND (Micron 1 Gb @ CS1)
- `0xBC000000`: FTDMAC020 DMA
- `0xC0000000`: PL111 LCD controller
- `0xC8010000`: Triple DES
- `0xCC000000`: SHA-256 hash generator
- `0xDC000000`: PL190 VIC
