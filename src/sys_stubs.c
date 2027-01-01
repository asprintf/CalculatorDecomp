/* CFLAGS: -Os */
/* System call and battery hooks that this BootROM build leaves empty (0x0000DE28..0x0000DEC8).
   Nothing calls them, so they are named by address. */

int stub_zero_de28(void) { return 0; }
int stub_zero_de30(void) { return 0; }
int stub_zero_de38(void) { return 0; }
int stub_zero_de40(void) { return 0; }
void stub_nop_de54(void) {}
int stub_zero_de58(void) { return 0; }
int stub_zero_de60(void) { return 0; }
int stub_zero_de68(void) { return 0; }
int stub_zero_de70(void) { return 0; }
int stub_zero_de78(void) { return 0; }
int stub_zero_de88(void) { return 0; }
int stub_zero_de90(void) { return 0; }
int stub_minus1_de98(void) { return -1; }
int stub_clear_dea0(int *out) { *out = 0; return 0; }
int stub_one_deb0(void) { return 1; }
int stub_one_deb8(void) { return 1; }
int stub_one_dec0(void) { return 1; }
int stub_one_dec8(void) { return 1; }

/* 0x0000E7B8, 0x0000E7BC, 0x0000EBE0: empty hooks. */
void stub_nop_e7b8(void) {}
void stub_nop_e7bc(void) {}
void stub_nop_ebe0(void) {}
