# Hardware registers of the CX II

The registers this boot ROM uses, where their names come from and how sure we are. The structs and bit
names are in the source files listed here. `+0x..` is the offset from the base address.

**How sure**
- **Confirmed:** a public manual or driver describes the part, and the ROM uses the register that way.
- **Code:** only the ROM's own use of the register gives its meaning.
- **Likely:** the name comes from Hackspire or Firebird, and nothing in the ROM contradicts it.
- **Unknown:** the source names the register after its offset.

**Sources**
- ARM manuals: PL011 (UART), SP804 (timers), SP805 (watchdog), PL190 (interrupts).
- Linux `include/linux/amba/pl080.h`, which covers the Faraday FTDMAC020.
- The Faraday A369 patches on the qemu-devel list (March 2013, v6): FTSPI020, FTDMAC020 and FTDDRII030.
- The [Hackspire wiki](https://hackspire.org): CX II memory map, keypad, GPIO, SHA-256, 3DES and PMU notes.
- The Firebird emulator, as a cross-check only.

Only names and facts were taken from these sources, no text or code.

## Memory map

| Address | Block | Source file | How sure |
|---|---|---|---|
| `0x00000000`, `0xA0000000` | Boot ROM and its mirror | | Confirmed |
| `0x10000000` | SDRAM | | Confirmed |
| `0x90000000` | GPIO | `drivers/gpio.c` | Code, Hackspire |
| `0x90010000`, `0x900C0000`, `0x900D0000` | Timers 0, 1, 2 (SP804) | `drivers/timer.h` | Confirmed |
| `0x90020000`, `0x90070000` | UART 1, 2 (PL011) | `drivers/uart.h` | Confirmed |
| `0x90030000` | Fastboot RAM, 4 KiB, survives a reset | `boot/fastboot.c` | Code, Hackspire |
| `0x90040000`, `0x90080000` | FTSSP010 SPI (LCD, cradle) | not used | Likely |
| `0x90050000` | I2C (touchpad) | not used | Likely |
| `0x90060000` | Watchdog (SP805) | `drivers/watchdog.c` | Confirmed |
| `0x90090000` | Real-time clock | not used | Likely |
| `0x900A0000` | Miscellaneous: chip ID, reset | `platform/model.h` | Code, Hackspire |
| `0x900B0000` | FTADCC010 ADC | `startup/startup.S`, `platform/soc_tables.S` | Likely |
| `0x900E0000` | Keypad controller | `boot/keypad.c` | Code, Hackspire |
| `0x90110B00` | Protected block, see below | `startup/early_boot.S` | Unknown |
| `0x90120000` | SDRAM controller (FTDDR3030) | `drivers/sdram.c` | Confirmed (two registers) |
| `0x90130000` | LCD backlight | `platform/sleep.S` | Likely |
| `0x90140000` | Aladdin PMU | `drivers/pmu.h` | Code |
| `0xA4000000` | Internal SRAM, 256 KiB | | Confirmed |
| `0xA8000000` | Display SRAM | not used | Likely |
| `0xAC000000` | SDIO controller | not used | Likely |
| `0xB0000000`, `0xB4000000` | FOTG210 USB (top, bottom) | not used | Likely |
| `0xB8000000` | Serial flash controller (FTSPI020) | `drivers/serial_flash.h` | Confirmed |
| `0xBC000000` | DMA (FTDMAC020) | `drivers/dma.c` | Confirmed |
| `0xC0000000` | LCD controller (PL111) | `platform/sleep.S` | Likely |
| `0xC8010000` | Triple DES | `startup/early_boot.S` | Code, Hackspire |
| `0xCC000000` | SHA-256 | `drivers/crypt_sha.h` | Code, Hackspire |
| `0xDC000000` | Interrupt controller (PL190) | `platform/vic.c` | Confirmed |

## PMU (`0x90140000`)

No public manual is known, so these names come from what the ROM does.

| Offset | Name | What the ROM shows |
|---|---|---|
| `+0x00` | `wakeup_status` | Pending wake-up sources, one bit each; writing 1 clears one |
| `+0x04` | `wakeup_enable` | Which of them may wake the calculator up |
| `+0x08` | `power_ctrl` | Two power rails (bits 10-11 and 12-13) and two bits that the USB wake-up sources need. Bit 24 is set with every rail change. What the rails feed is not known |
| `+0x20` | `ctrl` | Sleep commands, the reset command (`0x80`) and the CPU clock divider (bits 20-23) |
| `+0x24` | `int_status` | Written back with the value just read after every clock change, so writing 1 clears a bit |
| `+0x30` | `pll_ctrl` | Bit 0 enables the PLL, bit 4 selects the 24 MHz oscillator, bits 16-20 divide and bits 24-31 multiply |
| `+0x50`, `+0x60` | `periph_en0`, `periph_en1` | One bit per peripheral. The ROM sets it before using the peripheral and clears it afterwards, like a clock enable. Hackspire reads the same bits the other way round, as "disable bus access" |
| `+0x808`, `+0x80C` | `efuse0`, `efuse1` | Chip ID and five fuse bits |
| `+0x810` | `status` | Bit 4 is clear while the chip runs at 48 MHz without the PLL; bit 8 is clear while ON is pressed; bit 0 is unknown |
| `+0x858` | `rail_status` | Bits 2-3 and 4-5 are set once rail 0 and rail 1 are ready |
| `+0x800`, `+0x804`, `+0x814`, `+0x818`, `+0x830`, `+0x834`, `+0x83C`, `+0x840`, `+0x850`, `+0x854` | `reg_...` | Unknown |

## GPIO (`0x90000000`)

Five banks of 8 pins, at `+0x00`, `+0x40`, `+0x80`, `+0xC0` and `+0x140`. Registers are 8 bits wide.

| Offset in bank | Name | |
|---|---|---|
| `+0x00` | `GPIO_INT_PENDING` | Interrupt status after masking |
| `+0x04` | `GPIO_INT_STATUS` | Write 1 to acknowledge |
| `+0x08`, `+0x0C` | `GPIO_INT_ENABLE`, `GPIO_INT_DISABLE` | Write 1 to enable or disable |
| `+0x10` | `GPIO_DIRECTION` | 1 = input |
| `+0x14`, `+0x18` | `GPIO_OUTPUT`, `GPIO_INPUT` | |
| `+0x1C`, `+0x20` | `GPIO_INVERT`, `GPIO_STICKY` | Names from Hackspire |
| `+0x24` | `GPIO_REG_24` | Unknown |

## Keypad (`0x900E0000`)

| Offset | Name | |
|---|---|---|
| `+0x00` | `ctrl` | Scan mode in bits 0-1, then the delays between rows and between scans |
| `+0x04` | `size` | Rows in bits 0-7, columns in bits 8-15 |
| `+0x08`, `+0x0C` | `int_status`, `int_enable` | Bit 0 = scan finished |
| `+0x10` | `rows` | One halfword per row |
| `+0x30`..`+0x3C` | `gpio` | Role unknown |
| `+0x40` | `touchpad_int_enable` | Name from Hackspire |

## SHA-256 (`0xCC000000`) and protected registers

| Offset | Name | |
|---|---|---|
| `+0x00` | `ctrl` | `0x10` resets, `0x0A` starts the first block and `0x0E` a later one. The ROM polls bit 11 for busy; Hackspire names bit 0 |
| `+0x08` | `write_allow` | Which protected blocks accept writes (Hackspire) |
| `+0x10`, `+0x60` | `block`, `digest` | Big-endian |

`0x90110B00`..`0x90110B10` is guarded by the boot ROM services: ordinary service calls may not write to it,
and service 8 loads one of a few presets into it. Its purpose is not known.

## Smaller blocks

- **SDRAM controller:** `+0x04` holds the start command (bit 0) and "initialised" (bit 8). FTDDRII030 defines
  both bits the same way. `+0x10` holds the size code of each rank; that one is known from the code only.
- **Timers:** the clock select register at `+0x80` is not part of an SP804. Its values are from Hackspire.
- **Miscellaneous:** `+0x00` is the chip ID in bits 0-23 and a tag in bits 24-31; writing 2 to `+0x08` resets the
  chip. Each generation has its own ID, which the source names after TI's codenames:

  | ID | Codename | Calculator |
  |---|---|---|
  | `0x10` | Phoenix | TI-Nspire (Clickpad and Touchpad) |
  | `0x101` | Firebird | TI-Nspire CX; the CM ("Rabbit") has the same ID |
  | `0x202` | Aladdin | TI-Nspire CX II |

  The IDs and the first two codenames are from Hackspire. "Aladdin" is also in the ROM ("Aladdin PMU").
  The Firebird emulator named under Sources is something else.
- **Serial flash:** bits 29-31 of the feature register (`+0x54`) are unknown.
