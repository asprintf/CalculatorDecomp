/* CFLAGS: -Os */
/* One-line wrappers around functions defined in other files. */

#include "drv.h"
#include "libc.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

extern void *Dyn_Alloc_Zero_Words(unsigned int count, unsigned int align);

void thunk_memcpy(void *dst, const void *src, unsigned int len) { memcpy(dst, src, len); }
void thunk_memset(void *dst, int val, unsigned int len) { memset(dst, val, len); }
void thunk_console_puts(void *s) { console_puts(s); }

int thunk_dmc_deallocate(void *p) { return DMC_Deallocate_Memory(p); }
/* allocate a zeroed 4 KiB table, 4 KiB aligned. */
void *alloc_4k_table(void) { return Dyn_Alloc_Zero_Words(1024, 4096); }
/* allocate a zeroed 1 KiB table (ARMv5 coarse page table), 1 KiB aligned. */
void *alloc_1k_table(void) { return Dyn_Alloc_Zero_Words(256, 1024); }

int stub_zero_116a4(void) { return 0; }
int stub_zero_116ac(void) { return 0; }

int nand_raw_cmd_3ee(unsigned int a, unsigned int b) { return drv8_cmd_3ee(0x20524157u, a, b); }
int nand_raw_cmd_3ec(unsigned int a, unsigned int b, unsigned short c) { return drv8_cmd_3ec(0x20524157u, a, b, c); }
int nand_raw_cmd_3eb(unsigned int a, unsigned int b, unsigned short c) { return drv8_cmd_3eb(0x20524157u, a, b, c); }
