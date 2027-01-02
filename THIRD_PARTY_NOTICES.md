# Third-Party Notices

This repository contains decompilation source code, tests, and tooling. It is
**not** a clean-room project (see section 2). The following third-party
software, libraries, specifications, and trademarks are referenced,
reconstructed, or used when building locally. They are **not** relicensed under
CalculatorDecomp's `LICENSE`; each remains subject to its own owner's rights
and license terms.

---

## 1. OpenSSL 0.9.7m (`src/ncs_*.c`, `src/ncs_*.h`)

Portions of the cryptographic, big-number (`bn_*`), RSA (`rsa_*`), and ASN.1
(`asn1_*`) modules correspond to **OpenSSL 0.9.7m**, distributed under the
OpenSSL License (BSD-style with advertising clause) and Original SSLeay License:

- Copyright (c) 1998–2007 The OpenSSL Project. All rights reserved.
- Copyright (c) 1995–1998 Eric Young (eay@cryptsoft.com). All rights reserved.
- This product includes software developed by the OpenSSL Project for use in
  the OpenSSL Toolkit (`http://www.openssl.org/`).
- This product includes cryptographic software written by Eric Young
  (`eay@cryptsoft.com`).
- Redistribution and use in source and binary forms, with or without
  modification, must retain the above copyright notice, this list of
  conditions, and the OpenSSL/SSLeay disclaimers, and acknowledge the OpenSSL
  Toolkit in advertising materials mentioning features or use of this software
  as required by the OpenSSL 0.9.7m license.

---

## 2. Mentor Graphics — Nucleus PLUS v1.15 (`src/nucleus/*`)

The RTOS modules under `src/nucleus/` reconstruct the **Nucleus PLUS v1.15**
code present in the TI-Nspire CX II BootROM (`Copyright MGC 2005 - Nucleus PLUS
- v. 1.15`). They are **not** clean-room work: they were written from ROM
disassembly, and proprietary Nucleus PLUS v1.14 source code was also consulted
during development. At least `TCC_Create_Task` in `src/nucleus/tcc.c` was
restructured to follow that source's layout.

- Nucleus and Nucleus PLUS are trademarks/products of Mentor Graphics
  Corporation (now Siemens EDA).
- Rights in Nucleus PLUS remain with its owner; CalculatorDecomp's `LICENSE`
  does not grant any rights in it.
- This project is not affiliated with, endorsed by, or sponsored by Mentor
  Graphics or Siemens.

---

## 3. Texas Instruments — TI-Nspire CX II BootROM

- TI-Nspire and TI-Nspire CX II are trademarks of Texas Instruments
  Incorporated (`Copyright (c) 2006-2018 Texas Instruments`).
- **This repository does not contain any TI BootROM image or key material.**
- Users must supply their own lawfully obtained `rom/btrom.img.tns` dump
  locally (ignored by git).
- Any output image produced locally by linking or copying bytes from a
  user-supplied dump (including via `tools/inject_keys.py`) contains
  third-party/device data and must **not** be committed, uploaded, or
  redistributed.

---

## 4. Sourcery G++ Lite 2009q3-68 / GCC 4.4.1 `libgcc.a`

Byte-matching builds and differential tests link against or verify against
`libgcc.a` from **arm-none-eabi-gcc (Sourcery G++ Lite 2009q3-68) 4.4.1**
(CodeSourcery / Mentor Graphics / GNU Compiler Collection).

- GCC runtime library (`libgcc.a`) is copyright Free Software Foundation, Inc.
  and distributed under the **GNU General Public License v3 (GPLv3)** with the
  **GCC Runtime Library Exception, version 3.1**.
- The toolchain itself is not committed to this repository; it is downloaded
  locally via `tools/setup_toolchain.py` (into gitignored `toolchain/`).

---

## 5. Hackspire CX II MMIO Documentation & Community References

Hardware register names, MMIO base addresses, and peripheral documentation used
for naming and comments draw on community reverse-engineering documentation from
the **Hackspire** wiki and related TI-Nspire community references. All rights
remain with their respective authors and contributors.

Register names of the Faraday parts (FTSPI020, FTDMAC020, FTDDR3030) also draw on
the Linux kernel headers and on Faraday's patches to the qemu-devel mailing list.
Only names and facts were used, no code. `docs/MMIO.md` says which source each
name comes from.

---

## 6. zlib 1.2.3 (`src/bootloader/zlib/*`)

The boot loader contains the unpacking half of **zlib 1.2.3**
(`inflate 1.2.3 Copyright 1995-2005 Mark Adler`). The files in
`src/bootloader/zlib/` are the original ones from `zlib-1.2.3.tar.gz`. The only
change is two comment lines at the top of each `.c` file, which hold the
compiler flags. They remain under the zlib license, whose full text is in
`src/bootloader/zlib/zlib.h`:

- Copyright (C) 1995-2005 Jean-loup Gailly and Mark Adler.
