#ifndef SYS_STUBS_H
#define SYS_STUBS_H

/* Which stage this image is. */
#ifdef BOOTLOADER
#define BOOT_STAGE 1
#else
#define BOOT_STAGE 0
#endif

/* Hooks that this boot ROM build leaves empty. The ones without a caller are named by address. */

unsigned int *get_errno_addr(void);
int adc_read(int a);
int pmu_rails_busy_stub(void);
void log_stub(); /* (file, line, code, argc, fmt, ...) */
int boot_get_stage(void);
int stub_zero_de28(void);
int stub_zero_de30(void);
int stub_zero_de38(void);
int stub_zero_de40(void);
void stub_nop_de54(void);
int stub_zero_de58(void);
int stub_zero_de60(void);
int stub_zero_de68(void);
int stub_zero_de70(void);
int stub_zero_de78(void);
int stub_zero_de88(void);
int stub_zero_de90(void);
int stub_minus1_de98(void);
int stub_clear_dea0(int *out);
int stub_one_deb0(void);
int stub_one_deb8(void);
int stub_one_dec0(void);
int stub_one_dec8(void);
void stub_nop_e7b8(void);
void stub_nop_e7bc(void);
void stub_nop_ebe0(void);

#endif /* SYS_STUBS_H */
