/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* System call and battery hooks that this BootROM build leaves empty. Most have no caller, so they are
   named by address. */

#include "sys_stubs.h"

extern unsigned int g_var_cc5c;

int stub_zero_de28(void) { return 0; }

int stub_zero_de30(void) { return 0; }

int stub_zero_de38(void) { return 0; }

int stub_zero_de40(void) { return 0; }

/* return address of g_var_cc5c. */
unsigned int *get_var_cc5c_addr(void) { return &g_var_cc5c; }

void stub_nop_de54(void) {}

int stub_zero_de58(void) { return 0; }

int stub_zero_de60(void) { return 0; }

int stub_zero_de68(void) { return 0; }

int stub_zero_de70(void) { return 0; }

int stub_zero_de78(void) { return 0; }

/* no-op stub returning 0. */
int stub_zero_de80(int a) { (void)a; return 0; }

int stub_zero_de88(void) { return 0; }

int stub_zero_de90(void) { return 0; }

int stub_minus1_de98(void) { return -1; }

int stub_clear_dea0(int *out) { *out = 0; return 0; }

int stub_one_deb0(void) { return 1; }

int stub_one_deb8(void) { return 1; }

int stub_one_dec0(void) { return 1; }

int stub_one_dec8(void) { return 1; }

/* no-op stub returning 0. */
int stub_zero_ded0(void) { return 0; }

/* compiled-out log call. Empty parentheses, not `...`: a variadic definition
   would spill r0-r3, and the ROM has a single `bx lr`. */
void nop_ded8() {}

/* no-op stub returning 0 (checked on reboot mode 1). */
int stub_zero_df6c(void) { return 0; }

/* stub_nop_e7b8, stub_nop_e7bc, stub_nop_ebe0: empty hooks. */
void stub_nop_e7b8(void) {}

void stub_nop_e7bc(void) {}

void stub_nop_ebe0(void) {}
