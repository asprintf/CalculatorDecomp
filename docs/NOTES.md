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
  - **Known anomaly:** `0x097A4..0x09814` (`fatal_err.c`) is the only contiguous block in the ROM with APCS frame pointers (`mov ip, sp; stmfd sp!, {..., fp, ip, lr, pc}`). This does not point to another compiler: all 5 functions in it match with GCC 4.4.1 and its per-file flags. `fatal_error_handler` passes the error code to hook 0 (`boot_kernel_error(int code)`); leaving that argument out changes the register choice.
- **Baseline flags:**
  ```text
  -O2 -funroll-loops --param max-unroll-times=2 -mcpu=arm926ej-s -mabi=aapcs -mfloat-abi=soft -marm -fomit-frame-pointer -fno-builtin
  ```
- **Per-component optimization levels observed:**
  - Nucleus PLUS v1.15 (`src/nucleus/{csc,dmf,inc,ioc,tmc,tmi}.c`), `libc` (`src/libc/libc.c`), `ctype` (`src/libc/ctype.c`): `-O2` (or `-O2 -fno-strict-aliasing` on `dmc.c`, `dms.c`, `iof.c`, `nucleus_part.c`, `pmc.c`, `smc.c`, `tcc.c`, `libc.c`)
  - `printf_core.c`, `printf_fmt.c`: `-O2 -funroll-loops --param max-unroll-times=2 -fno-strict-aliasing`
  - Driver modules (`nand_geom.c`, `vic.c`, `pmu.c`, `uart_regs.c`, `irq_table.c`, etc.): `-Os` (or `-Os -fno-strict-aliasing`)
  - OpenSSL 0.9.7m (`src/crypto/ncs_asn1.c`, `src/ncs_bn*.c`, `src/crypto/ncs_rsa.c`): `-Os -fno-strict-aliasing`
  - Stack-canary TUs (`src/boot/device_id.c`, `src/boot/tlv.c`, `src/drivers/sha256.c`): `-Os -fstack-protector` (`-fno-strict-aliasing` on `sha256.c`)
- **Multilib:** default ARMv4T `libgcc.a` (no `CLZ` instructions anywhere in the ROM)

### `libgcc.a` Byte-for-Byte Verification (3,256 / 3,256 non-relocated bytes)
| Archive member | ROM offset | Size | Non-reloc diff |
|---|---:|---:|---|
| `_udivsi3.o` | `0x135ec` | 276 B | 0 B (only 3-byte `b __aeabi_idiv0` reloc) |
| `_dvmd_tls.o` | `0x13700` | 4 B | 0 B (`__aeabi_idiv0`, a bare `bx lr`) |
| `_divsi3.o` | `0x1f0a0` | 328 B | 0 B (only 2-byte `b __aeabi_idiv0` reloc) |
| `_arm_addsubdf3.o` | `0x1f1e8` | 1,052 B | 0 B |
| `_arm_muldivdf3.o` | `0x1f604` | 1,180 B | 0 B |
| `_arm_cmpdf2.o` | `0x1faa0` | 324 B | 0 B (only 6 unlinked `bl 0` relocs) |
| `_arm_fixdfsi.o` | `0x1fbe4` | 92 B | 0 B |

### Key C Codegen Matches
- `0x155fc` (`strlen`), `0x153fc` (`memcmp`), `0x157e8` (`reverse_bytes`): 100.0% exact match at plain `-O2` (with `ivopts` enabled)
- `0x15498` (`memset`): unroll-by-2 short, word-splat, align, word-fill, cleanup, and byte-tail loops
- `0x15624` (`strncpy`): exact 8 `strb`s and unroll-by-2 copy + zero-fill loops (73.4%, +4 B)
- `0x156fc` (`memcpy_words`, called by `memcpy` at `0x15494`): hand-written ARM assembly in `src/libc/memcpy.S` (byte-matching 100.0%, 8/8 `.S` files)
- `0x010c0`, `0x010d0`, `0x010ec`: exact matches including `rsbs; movcc` logical NOT and redundant `ldrne r3, [pc, #4]` reloads
- Fully byte-matched modules: `src/drv_clients.c` (73/73), `src/nucleus/nucleus_init.c` (24/24), `src/drivers/drv_mgr.c` (20/20), `src/drivers/gpio.c` (5/5), `src/drivers/dma.c` (4/4), `src/crypto/ncs_bn_add.c` (4/4), `src/crypto/ncs_bn_gcd.c` (3/3), `src/crypto/ncs_bn_ctx.c` (2/2), `src/crypto/ncs_bn_div.c` (1/1), `src/nucleus/smc.c` (5/5), `src/nucleus/inc.c` (2/2), `src/nucleus/ioc.c` (2/2), `src/nucleus/tmi.c` (1/1)
- OpenSSL 0.9.x modules: `src/crypto/ncs_asn1.c` (18/19), `src/crypto/ncs_bn.c` (56/56), `src/crypto/ncs_rsa.c` (28/29). Functions use their OpenSSL names; vendor-only helpers keep the `ncs_` prefix. `i2d_RSAPrivateKey` / `d2i_RSAPrivateKey` follow the 0.9.6 macro-style sources (`i2d_r_pr.c`, `d2i_r_pr.c`), which 0.9.7 no longer has, and `RSA_eay_private_decrypt` lacks the local-blinding block of 0.9.6m / 0.9.7m.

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

## Full Image
`make match-rom` links all sources with everything at its original address and compares the 256 KB with your dump (`tools/link_rom.py`).

- Initialised data is stored at `0x2233C..0x23717` and copied to SRAM `0xA4027800..0xA4028BDB` at startup. Main tables: `src/drivers/drv_table.c` (13 drivers), `src/platform/rom_tables.c`, `src/platform/err_table.c`, `src/crypto/ncs_methods.c`, `src/startup/startup_data.c` (interrupt handlers, MMU sections, constructors).
- `decomp/strings.tsv` holds the address of every string literal. It is generated by `--update-strings`.
- **Not in the repository, copied from your dump:** the RSA key tables (`0x1FC70..0x203DF`) and `0x26000..0x277FF` (3DES keys 0 to 31, then data of unknown purpose). Without a dump they are zero.
- The other 3DES key block (`0x27800..0x27FFF`) is zero, as in a normal dump. `make rom KEYS=image` copies it from a local image that has the keys.

## Subsystem Anchors (from `strings.json` xrefs)
- `0x02C7C`: `ISRMGR` (`isrmgr_init`)
- `0x05634`: NAND bad-block list (`nand_print_bad_blocks`)
- `0x075B8`: Aladdin PMU (`../device/pmu/src/pmu.c`, `TI_PMU_wakeupStatus`)
- `0x0883C`: UART TX task (`uart_tx`)
- `0x0D39C`–`0x0FB50`: BootROM main stage (`panic.ldf`, `setShipMode`, Recovery, Fastboot, SDRAM test, NAND check, XMODEM, keypad, battery, power-off, `Build: 2018/3/2, 14:16:20`)
- `0x135EC`: `libgcc` `_udivsi3.o`
- `0x13704`–`0x13760`: `ctype` (`isdigit`, `isxdigit`, `toupper`)
- `0x15494`–`0x157FF`: `libc` (`memcpy`, `memset`, `strlen`, `strncpy`, `memcpy_words`) — note: `strlen` matches 100% **with** `ivopts` enabled
- `0x1695C`: `DMA_HISR`
- `0x171F0`: Nucleus PLUS v1.15 banner xref
- `0x19304`–`0x19C50+`: OpenSSL 0.9.7m ASN.1 / bignum (`src/crypto/ncs_asn1.c`, `src/ncs_bn*.c`, `src/crypto/ncs_rsa.c`)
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

## Mutation Testing Audit (ARMv5TE Machine-Code Mutants)
In-memory ARM instruction mutation testing across all 840 functions in `tests/difftest.py` (using ELF `$a`/`$d` mapping symbols to skip literal pools, up to 25 stratified mutants per function, smoke + up to 200 fuzz cases per survivor; `7,948` total mutants across `826` mutated functions, `14` pure `nop_*`/single-word functions with zero eligible mutants).

### Overall Before / After
| Metric | Baseline | Step 1 (global checks) | Step 2 (batch 1) | Step 3 (batch 2) |
|---|---:|---:|---:|---:|
| Mutants killed | 5,032 / 7,948 (63.3%) | 5,145 / 7,948 (64.7%) | 5,278 / 7,948 (66.4%) | **5,378 / 7,948 (67.7%)** |
| Functions at 100% kill | 388 / 826 (47.0%) | 395 / 826 (47.8%) | **418 / 826 (50.6%)** | 416 / 826 (50.4%) |
| Functions at 0% kill | 38 | 32 | 12 | **11** (all `<= 56 B`) |
| Surviving `store_drop` | 229 / 1,006 | 228 / 1,006 | 215 / 1,006 | **195 / 1,006 (80.6% killed)** |
| Surviving `bl_skip` | 844 / 1,761 | 798 / 1,761 | 766 / 1,761 | **744 / 1,761 (57.8% killed)** |

### By Mutation Kind (Baseline → Step 3)
| Kind | Baseline | Step 3 |
|---|---:|---:|
| `alu_flip` (`ADD<->SUB`, `AND<->ORR`, …) | 212 / 339 (62.5%) | 229 / 339 (67.6%) |
| `bl_skip` (NOP `bl`) | 917 / 1,761 (52.1%) | 1,017 / 1,761 (57.8%) |
| `branch_cond` (cond/boundary flip) | 779 / 1,190 (65.5%) | 835 / 1,190 (70.2%) |
| `branch_inv` (hard inverse branch) | 233 / 319 (73.0%) | 254 / 319 (79.6%) |
| `cond_op` (conditional non-branch flip) | 393 / 695 (56.5%) | 420 / 695 (60.4%) |
| `getter_zero` / `getter_one` | 50 / 50 (100.0%) | 50 / 50 (100.0%) |
| `imm_tweak` (`imm8 ^ 1`) | 1,654 / 2,569 (64.4%) | 1,745 / 2,569 (67.9%) |
| `load_drop` | 6 / 6 (100.0%) | 6 / 6 (100.0%) |
| `store_drop` (NOP `str`/`strh`/`stm`) | 777 / 1,006 (77.2%) | 811 / 1,006 (80.6%) |
| `tail_skip` (NOP tail `b`) | 11 / 13 (84.6%) | 11 / 13 (84.6%) |

### Key Strengthened Functions (Before → Step 2)
| Function | Before | Step 2 | Delta | Change / Bug Found |
|---|---:|---:|---:|---|
| `RSA_padding_check_PKCS1_OAEP` | 0/25 | **25/25** | +25 | Non-zero `num`/`em_len`, `nu_stub_zero_18380=1`, `DMC_Deallocate_Memory` 0/1 |
| `BN_mod_exp_mont` | 0/25 | **20/25** | +20 | Multi-bit/window cases; **fixed bug**: returned `r` instead of `1` (and `BN_set_word(r, 0u)` on `aa == 0`) |
| `tlv_parse_fw_header` | 1/25 | **19/25** | +18 | Full TLV tag stream (`0x5100..0x5900`) + `0xAA` sentinel buffer |
| `RSA_eay_mod_exp` | 0/25 | **14/25** | +14 | Non-NULL `ctx`, `rsa[12]=4`, cached/uncached `mont`, fallback callback |
| `BN_from_montgomery` | 1/25 | **12/25** | +11 | Non-zero `nl`/`ri_words` + sentinel; **fixed bug**: `i <= total` → `i < total` (1-word OOB zero) |
| `TMI_Initialize` | 7/17 | **17/17** | +10 | `0xAA` sentinel across `0xA402FCD8..0xA402FD70` |
| `boot_print_clocks` | 0/6 | **6/6** | +6 | Stubbed `drv15_get_3fa/b/c` with distinct MHz and checked `console_printf` args |
| `wait_pmu_flag_7180` | 1/8 | **7/8** | +6 | Tested both `0x40A` and `0x123`; mirrored `delay_ms` logger |
| `spi_nand_read_full_page` | 0/7 | **5/7** | +5 | Logged `spi_nand_read_page_bytes` returning `0` and `-1` |
| `delay_ms` | 0/6 | **4/6** | +4 | Added `ms=1, 5` with `_make_timer2_tick` |
| `pack_nibbles_fad8` | 0/4 | **4/4** | +4 | Patched `drv23_get_u16_3ea/3eb` (was clobbering 4-byte thunks) |
| `gpio_pin28_reset_12` | 0/3 | **3/3** | +3 | Trampoline-logged `gpio_pin28_pulse` and `gpio_pins_28_27_off` |
| `tlv_verify_signed_image` | 0/25 | **3/25** | +3 | Added `preset_hash` and SHA-256 loop paths with `progress_cb` |
| `batt_is_low` / `batt_is_ok` | 0/3 | **2/3** | +2 | Stubbed `0xDE80` across `0xBB6..0xBB9` |
| `nand_call_4a6c_page_off` | 0/2 | **2/2** | +2 | Logged `spi_nand_read_page_bytes` call |
| `model_init_3e34` | 0/2 | **2/2** | +2 | Logged `sdram_total_size` for `0x101`/`0x202` |
| `drv_get_info_14/18/28` | 0/1 | **1/1** | +1 | Logged `drv8_init_info_3e8` call |
| `keypad_get_4e/46/56` | 0/1 | **1/1** | +1 | Removed from `is_void` so `r0` is compared; added real chords |
| `keypad_copy_state` | 0/1 | **1/1** | +1 | `0xAA` sentinel + 20-byte non-zero source |
| `nu_check_stack_get_f720/fcc0` | 0/1 | **1/1** | +1 | Logged `rtos_check_stack` (`0xC8E0`) |
| `drv16_cmd_3eb/3ea/3e9 (0x12C84..0x12D90)` | 2–3/3–4 | **100%** | +1 each | Custom `ioctl3_desc_code` copies 16-byte `SpiDesc` at `*(req+16)` |
| `boot_load_nand_image` | 2/25 | **21/25** | +19 | Full success + failure paths (`0x10000000` load/zeroing) |
| `RSA_eay_public_encrypt` | 0/25 | **17/25** | +17 | Padding modes 1/3/4/9, cached & uncached `mont` |
| `RSA_eay_private_encrypt` | 2/25 | **15/25** | +13 | Padding modes 1/3/9, CRT & modexp paths |
| `tlv_parse_header_desc` | 2/25 | **15/25** | +13 | Valid `0x8000`+`0x8200`+`0x8210` and `0x8070` TLV streams |
| `RSA_eay_private_decrypt` | 1/25 | **13/25** | +12 | Padding modes 1/2/3/4/99, CRT & modexp paths |
| `BN_mod_exp_recp` | 1/25 | **5/25** | +4 | Window loop (`w=3, 1`); **fixed bug**: returned `r` instead of `1` (and `BN_set_word(r, 0u)` when `g_ncs_fe48 == 0`) |
| `tlv_verify_cert_header` | 1/25 | **3/25** | +2 | Valid TLV, `stub_zero_df6c` 0/1, `crypto_verify_sig_sizes` 0/`0x80` |

### Remaining 11 Zero-Kill Functions (all `<= 56 B`)
- Likely equivalent / structural: `fatal_get_mode` (dead APCS `sub fp, ip, #4`), `pmu_get_table_6f48` (entry 17 matches default), `thunk_13138_b` (`NOP` falls through into `boot_d3d8` which also calls `wdog_disable`), `uart_reset_stats_save` (`memset` overwritten by `uart_save_regs`).
- Still worth strengthening later: `uart_has_44`/`uart_has_60` (0/4), `TI_PMU_wakeupStatus` (0/3), `irq4_dispatch_ff2c` (0/3), `nand_print_info_eba8` (0/3), `boot_d990` (0/1), `thunk_fd64` (0/1).

### Uncapped Sweep (all 11,509 mutants, `--max-muts-per-func 0`)
| Metric | Uncapped Before | Uncapped After Batch 3 |
|---|---:|---:|
| Mutants killed | 7,853 / 11,509 (68.2%) | **8,116 / 11,509 (70.5%)** |
| `store_drop` killed | 1,113 / 1,428 (77.9%) | **1,188 / 1,428 (83.2%)** |
| `branch_inv` killed | 303 / 369 (82.1%) | **316 / 369 (85.6%)** |
| `branch_cond` killed | 1,321 / 1,833 (72.1%) | **1,371 / 1,833 (74.8%)** |
| `bl_skip` killed | 1,330 / 2,334 (57.0%) | **1,363 / 2,334 (58.4%)** |

Batch 3 highlights:
- `DMC_Deallocate_Memory`: `17/114 (14.9%)` → **`110/114 (96.5%)`** (+93; all 4 coalesce modes, bad guard, waiter split & whole-block)
- `TCC_Resume_Task`: `9/63 (14.3%)` → **`58/63 (92.1%)`** (+49; ready-queue empty/non-empty, preemption, `g_nu_fc50 == 0`)
- `pmu_drv_ioctl`: `22/178 (12.4%)` → **`125/178 (70.2%)`** (+103; all 47 ioctl commands); **fixed bug**: case `1013` was overwriting `req[3]` with `pmu_set_rail_state`'s return value whereas ROM leaves `req[3]` untouched
- `spi_nand_read_otp_page1`: `4/39 (10.3%)` → **`22/39 (56.4%)`** (+18; happy path, `spi_nand_wait_ready` failure, `drv16_cmd_3e9` failure restore)
- Also verified in passing: `drv16_cmd_3eb/3ea/3e9 (0x12C84..0x12D90)` reserve 16 bytes below `lr` (`sub sp,#16; push {lr}; sub sp,#44; add ip,sp,#48; stm ip,{r0-r3}`), so the `stm` stays inside each function's own frame.

## Nucleus PLUS Behavioral Spec Audit (v1.14 Spec vs. v1.15 ROM)
Cross-checked the Nucleus PLUS component files (`src/nucleus/{dmc,dmf,dms,inc,ioc,iof,pmc,smc,tcc,tmc,tmi}.c`, formerly `nucleus_helpers.c`) against a prose behavioral specification of Nucleus PLUS v1.14 **and** our ROM disassembly (treating the ROM as ground truth where v1.14 and v1.15 differ):
- **Real bug fixed — `Dyn_Alloc_Zero_Words` (`0x112DC`):** Our C called `DMS_Allocate_Aligned_Memory(&g_nu_fc68, &p, count << 2, 0u, timeout)`, swapping `align` and `suspend` (which would cause divide-by-zero in `data % al`). ROM passes `r3 = arg1` (`align`) and `[sp] = 0` (`NO_SUSPEND`). Fixed in `src/crypto/ncs_bn.c` (formerly `src/nucleus/nucleus_helpers.c`) and updated `tests/difftest.py` to log and compare `(size, align, suspend)` instead of passing `(4, 0)`.
- **Verified ROM quirk (do NOT alter) — `DMC_Deallocate_Memory` (`0x9E48..0xA134`):** In the waiter wakeup loop (`0x9F00..0xA0CC`), the ROM compares `r5` (`next - prev`, the freed block's total size including its 16-byte header) against available free payload (`0x9F1C: cmp r5, r3`), and never loads `waiter->size` (`[r7, #16]`). Our second v1.14 behavioral spec confirms v1.14 compares `waiter->requested_size`, so this is a real **v1.15 ROM quirk** (kept verbatim to match the ROM).
- **Verified v1.14 → v1.15 ROM fixes/differences:**
  - **LISR table (`TCC_Register_LISR`, `TCC_Dispatch_LISR`):** v1.14 had a slot-0 sentinel collision bug (65 vectors, slots `0..8`). The CX II v1.15 ROM uses 33 vectors (`0..32`) and allocates slots `1..32`, keeping slot `0` strictly as the unregistered sentinel (still keeps the signed `vec > 32` check).
  - **Task time-slice rotation (`TCC_Time_Slice`):** Confirmed to be task time-slice rotation (called from `SYSTEM H` timer HISR `TMC_Timer_HISR`), not HISR activation reset. Comments and `struct NuTask` typing updated accordingly.
  - **Partition pools (`PMC_Deallocate_Partition`, `PMC_Allocate_Partition`, `PMC_Cleanup`):** Confirmed to match v1.14 fixed-size partition pools verbatim (`-34` without clearing `*out`, `-50` timeout, LIFO free list, global system lock `g_nu_f77c`).
  - **Delta timers (`TMC_Stop_Timer`, `TMC_Start_Timer`, `TMC_Timer_Expiration`, `TMC_Timer_HISR`, `TMI_Initialize`):** Confirmed verbatim (`g_nu_fd48` busy flag, `g_nu_fd68` state 0/1/2, `g_nu_fd54` time-sliced task pointer, `reschedule` reloaded after unlink in `TMC_Timer_Expiration`).
  - **Error/status codes:** All 24 service status codes and fatal error codes (`1`, `3`, `4`) match `nucleus1.14.md` §11 verbatim (`-15`, `-27`, `-32`, `-33`, `-34`, `-37`, `-48`, `-50`, `-51`, etc.).
- **Confirmed matching contracts:**
  - Two-tier protection & lock ordering: per-pool lock (`pool + 3`) always acquired before global system lock (`g_nu_f77c`); two-phase capture → drop global → lock `prot` → re-lock global → re-verify in `TCC_Task_Timeout` (timeout) and `TCC_Terminate_Task` (terminate).
  - Task resume (`TCC_Resume_Task`): delayed pure-suspend (`+25`), signal-active (`+90`), saved state (`+89`), active timer (`+116`), empty→non-empty bitmap updates, strict `<` priority preemption, `g_nu_fcb4 == 1` startup rule, switch signaled only when current thread ID is `"TASK"` (`0x5441534B`).
  - Semaphores (`SMC_Create_Semaphore`, `SMC_Release_Semaphore`, `SMC_Obtain_Semaphore`, `SMC_Delete_Semaphore`): FIFO (`suspend_type == 6`) vs priority (`!= 6`), direct handoff on release, delete clears ID under global lock, unlinks under registry lock, wakes all waiters accumulating `preempt`, relinquishes once after loop.
  - Dynamic memory pools (`DMC_Create_Memory_Pool`, `DMC_Allocate_Memory`, `DMS_Allocate_Aligned_Memory`, `DMC_Deallocate_Memory`): 16-byte block header + 8-byte free-list links (`min_alloc >= 28`, initial `avail = aligned_size - 40`), immediate bidirectional coalescing (4 cases), tail-split iff `avail >= min_alloc + 16 + req`, aligned allocate front-split gap `< min_alloc + 32` advances and drops alignment requirement if suspended (wait record stores only `req`).
  - Task create/suspend (`TCC_Create_Task`, `TCC_Suspend_Task`): non-self suspend yields while target holds protection (`+56`), double pure suspend sets delayed flag (`+25`), `ticks == -1` skips timer.

