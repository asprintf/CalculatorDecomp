/* CFLAGS: -Os -fstack-protector */
/* Hooks that this boot ROM build leaves empty. The ones without a caller are named by address. */

#include "sys_stubs.h"

extern unsigned int g_errno;

int stub_zero_de28(void) { return 0; }

int stub_zero_de30(void) { return 0; }

int stub_zero_de38(void) { return 0; }

int stub_zero_de40(void) { return 0; }

/* address of the error number, like __errno in newlib. pool_alloc.c stores 12 (out of memory). */
unsigned int *get_errno_addr(void) { return &g_errno; }

void stub_nop_de54(void) {}

int stub_zero_de58(void) { return 0; }

int stub_zero_de60(void) { return 0; }

int stub_zero_de68(void) { return 0; }

int stub_zero_de70(void) { return 0; }

int stub_zero_de78(void) { return 0; }

/* battery reading of one channel; the callers compare it with 2999 and 3000, which looks like mV. */
/* measure an ADC channel in mV. The boot ROM has no ADC driver. */
int adc_read(int a) { (void)a; return 0; }

int stub_zero_de88(void) { return 0; }

int stub_zero_de90(void) { return 0; }

int stub_minus1_de98(void) { return -1; }

int stub_clear_dea0(int *out) { *out = 0; return 0; }

int stub_one_deb0(void) { return 1; }

int stub_one_deb8(void) { return 1; }

int stub_one_dec0(void) { return 1; }

int stub_one_dec8(void) { return 1; }

/* nonzero would tell pmu_get_busy_level that deep sleep is not allowed. */
int pmu_rails_busy_stub(void) { return 0; }

/* compiled-out log call. Empty parentheses, not `...`: a variadic definition
   would spill r0-r3, and the ROM has a single `bx lr`. */
void log_stub() {}

/* inferred from its callers: 0 in the boot ROM, other values in the later boot stages built from the same
   source (they check more certificates and may load to other addresses). */
int boot_get_stage(void) { return BOOT_STAGE; }

/* stub_nop_e7b8, stub_nop_e7bc, stub_nop_ebe0: empty hooks. */
void stub_nop_e7b8(void) {}

void stub_nop_e7bc(void) {}

void stub_nop_ebe0(void) {}
