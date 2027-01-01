/* CFLAGS: -Os */
/* One-line wrappers around functions defined in other files. */

#include "drv.h"
#include "libc.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

extern void *Dyn_Alloc_Zero_Words(unsigned int count, unsigned int align);

/* 0x0000DF64 */
void thunk_memcpy(void *dst, const void *src, unsigned int len) { memcpy(dst, src, len); }
/* 0x0000DF68 */
void thunk_memset(void *dst, int val, unsigned int len) { memset(dst, val, len); }
/* 0x0000F3F8 */
void thunk_console_puts(void *s) { console_puts(s); }

/* 0x000112D8 */
int thunk_dmc_deallocate(void *p) { return DMC_Deallocate_Memory(p); }
/* 0x0001132C: allocate a zeroed 4 KiB table, 4 KiB aligned. */
void *alloc_4k_table(void) { return Dyn_Alloc_Zero_Words(1024, 4096); }
/* 0x00011338: allocate a zeroed 1 KiB table (ARMv5 coarse page table), 1 KiB aligned. */
void *alloc_1k_table(void) { return Dyn_Alloc_Zero_Words(256, 1024); }

/* 0x000116A4 */
int stub_zero_116a4(void) { return 0; }
/* 0x000116AC */
int stub_zero_116ac(void) { return 0; }

/* 0x000126E0 */
int nand_raw_cmd_3ee(unsigned int a, unsigned int b) { return drv8_cmd_3ee(0x20524157u, a, b); }
/* 0x00012704 */
int nand_raw_cmd_3ec(unsigned int a, unsigned int b, unsigned short c) { return drv8_cmd_3ec(0x20524157u, a, b, c); }
/* 0x00012720 */
int nand_raw_cmd_3eb(unsigned int a, unsigned int b, unsigned short c) { return drv8_cmd_3eb(0x20524157u, a, b, c); }
