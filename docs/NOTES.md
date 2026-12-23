# Technical Notes — TI-Nspire CX II BootROM

## Target
- Image: `btrom.img.tns` (512 KB, two identical 256 KB halves at `0x00000`–`0x3ffff` and `0x40000`–`0x7ffff`)
- Base address: `0x00000000` (ARM926EJ-S, ARMv5TE, little-endian, ARM mode)
- SRAM globals: `0xa402xxxx`
- Build timestamp in ROM (`0x21774`): `Build: 2018/3/2, 14:16:20`
- Embedded RTOS (`0x22248`): `Copyright MGC 2005 - Nucleus PLUS - v. 1.15`

## Compiler
Identified and verified byte-for-byte:

- **Toolchain:** `arm-none-eabi-gcc (Sourcery G++ Lite 2011.03-42) 4.5.2` (Mentor Graphics / CodeSourcery)
- **Baseline flags:**
  ```text
  -O2 -funroll-loops --param max-unroll-times=2 -mcpu=arm926ej-s -mabi=aapcs -mfloat-abi=soft -marm -fomit-frame-pointer -fno-builtin
  ```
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
- `0x155fc` (`strlen`): 10/10 exact instructions
- `0x15498` (`memset`): unroll-by-2 short, word-splat, align, word-fill, cleanup, and byte-tail loops (87 vs 89 insns)
- `0x15624` (`strncpy`): exact 8 `strb`s and unroll-by-2 copy + zero-fill loops
- `0x01000`, `0x01028`, `0x010c0`, `0x010d0`, `0x010ec`: exact matches including `rsbs; movcc` logical NOT and redundant `ldrne r3, [pc, #4]` reloads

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
