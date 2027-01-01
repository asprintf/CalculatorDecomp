#ifndef PMU_H
#define PMU_H

/* Aladdin PMU driver (15): clocks, sleep and wake-up. */

/* Registers of the Aladdin PMU. Registers whose purpose is not known are named after their offset. */
struct PmuRegs {
    unsigned int wakeup_status;     /* +0x00: pending wake-up sources, write 1 to clear */
    unsigned int wakeup_enable;     /* +0x04: sources that may wake the calculator up */
    unsigned int power_ctrl;        /* +0x08: PMU_POWER_* */
    unsigned int pad_0c[5];
    unsigned int ctrl;              /* +0x20: sleep and reset commands, CPU clock divider (PMU_CTRL_*) */
    unsigned int int_status;        /* +0x24: write 1 to clear */
    unsigned int pad_28[2];
    unsigned int pll_ctrl;          /* +0x30: PMU_PLL_*; a change raises an interrupt */
    unsigned int pad_34[7];
    unsigned int periph_en0;        /* +0x50: one bit per peripheral, see pmu_periph_on */
    unsigned int pad_54[3];
    unsigned int periph_en1;        /* +0x60: the same for another 32 */
    unsigned int pad_64[487];
    unsigned int reg_800;           /* +0x800 */
    unsigned int reg_804;           /* +0x804 */
    unsigned int efuse0;            /* +0x808: chip ID, high word */
    unsigned int efuse1;            /* +0x80C: chip ID, low 20 bits, and fuse bits 20-24 */
    unsigned int status;            /* +0x810: PMU_STATUS_* */
    unsigned int reg_814;           /* +0x814 */
    unsigned int reg_818;           /* +0x818 */
    unsigned int pad_81c[5];
    unsigned int reg_830;           /* +0x830 */
    unsigned int reg_834;           /* +0x834 */
    unsigned int pad_838;
    unsigned int reg_83c;           /* +0x83C */
    unsigned int reg_840;           /* +0x840 */
    unsigned int pad_844[3];
    unsigned int reg_850;           /* +0x850 */
    unsigned int reg_854;           /* +0x854 */
    unsigned int rail_status;       /* +0x858: PMU_RAIL*_READY */
};

#define PMU ((volatile struct PmuRegs *)0x90140000u)

#define PMU_POWER_USB_WAKE0  0x00000008u    /* needed for wake-up source 6 */
#define PMU_POWER_USB_WAKE1  0x00000020u    /* needed for wake-up source 7 */
#define PMU_POWER_RAIL0      0x00000C00u
#define PMU_POWER_RAIL1      0x00003000u
#define PMU_POWER_UPDATE     0x01000000u    /* set with every rail change */

#define PMU_CTRL_RESET       0x00000080u
#define PMU_CTRL_CPU_DIV(v)  ((((v) & 0x00F00000u) >> 20) + 1u)

#define PMU_PLL_ENABLE       0x00000001u
#define PMU_PLL_BYPASS       0x00000010u    /* run from the 24 MHz oscillator */
#define PMU_PLL_DIV(v)       (((v) & 0x001F0000u) >> 16)
#define PMU_PLL_MUL(v)       ((v) >> 24)

#define PMU_STATUS_PLL_USED  0x00000010u    /* clear while the chip runs at a fixed 48 MHz */
#define PMU_STATUS_ON_KEY    0x00000100u    /* clear while the ON key is pressed */

#define PMU_RAIL0_READY      0x0000000Cu
#define PMU_RAIL1_READY      0x00000030u

/* Private data of the driver. */
struct PmuPriv {
    unsigned char periph_bits[29];   /* +0x00: bit of each peripheral (0x80 = periph_en0, else periph_en1; 0xFF = none) */
    unsigned char wakeup_bits[17];   /* +0x1D: bit of each wake-up source (0xFF = none) */
    unsigned char bytes_2e[10];      /* +0x2E: 0, 1, 2, 3; not used here */
    unsigned int saved_int_enable;   /* +0x38: interrupts enabled before a suspend */
    unsigned int wakeup_enable;      /* +0x3C: last value written to PMU->wakeup_enable */
    unsigned int pad_40[4];          /* +0x40 */
    unsigned int saved_pll;          /* +0x50: PLL setting from before the clock was slowed down */
    unsigned char freq_step;         /* +0x54: frequency step in use, 14 if not one of the table */
    unsigned char next_freq_step;    /* +0x55: step asked for, 14 = none */
    unsigned char rail_state[2];     /* +0x56: 0 = on, 1 or 2 = off */
    unsigned int pad_58;             /* +0x58 */
};

struct PmuFreqEntry {
    unsigned int min_freq;
    unsigned int pll_ctrl;      /* value for PMU->pll_ctrl */
    unsigned int code;          /* see pmu_freq_to_code */
};

struct PmuPllEntry {
    unsigned int enable;
    unsigned int mul;
    unsigned int div;
    unsigned int pad_0c;
    unsigned int bypass;        /* run from the 24 MHz oscillator */
};

struct PmuFreqTbl {
    struct PmuFreqEntry entries[6];
    struct PmuPllEntry pll[14];
};

/* [0] 1 = the client reads the clock registers directly, [1] the driver handle */
struct PmuClient {
    unsigned int direct_reads;      /* read the clock registers without asking the driver */
    struct Driver *handle;
};

extern struct PmuClient g_pmu_client;
extern const struct PmuFreqTbl g_pmu_freq_tbl;
extern const unsigned int g_pmu_wakeup_names[17];
extern unsigned long long g_idle_ticks_mode9;

unsigned int pmu_calc_pll_freq(unsigned int cfg);
unsigned int pmu_get_clock_freq(unsigned int sel);
int pmu_periph_is_off(struct PmuPriv *pmu, int idx);
int pmu_rail0_is_ready(void);
int pmu_rail1_is_ready(void);
unsigned char pmu_get_rail_state(struct PmuPriv *pmu, int idx);
unsigned char pmu_find_wakeup_source(struct PmuPriv *pmu);
void pmu_wakeup_ack_all(void);
unsigned int pmu_get_on_key_level(void);
int pmu_find_freq_band(unsigned int freq);
unsigned int pmu_freq_to_code(unsigned int freq);
unsigned int pmu_pll_idx_to_code(int idx);
unsigned int pmu_pack_pll_cfg(int idx);
unsigned int pmu_encode_clk_freq_code(unsigned int cfg);
unsigned int pmu_inc_clamp_32(unsigned int v);
unsigned int pmu_dec_floor_3(unsigned int v);
unsigned int pmu_get_810_bit0(void);
void pmu_set_800_mode(unsigned int mode);
void pmu_clr_800_mode(unsigned int mode);
void pmu_set_804_bit8(void);
void pmu_clear_804_bit8(void);
void pmu_set_830_834_field(struct PmuPriv *pmu, int sel, const unsigned char *cfg);
void pmu_prepare_sleep(void);
int pmu_get_busy_level(struct PmuPriv *pmu);
void pmu_periph_off(struct PmuPriv *pmu, int idx);
void pmu_wakeup_disable(struct PmuPriv *pmu, int idx);
void pmu_periph_on(struct PmuPriv *pmu, int idx);
void pmu_wakeup_enable(struct PmuPriv *pmu, int idx);
void pmu_wakeup_ack(struct PmuPriv *pmu, int idx);
void pmu_set_818_bit4(struct PmuPriv *pmu, int on);
void pmu_rail0_off(void);
void pmu_rail1_off(void);
void pmu_set_mode(struct PmuPriv *pmu, unsigned char mode);
unsigned int pmu_step_clk_div(struct PmuPriv *pmu, int up);
void pmu_transition_band(struct PmuPriv *pmu, int idx);
int pmu_apply_pending_freq(struct PmuPriv *pmu);
void pmu_step_freq_down(struct PmuPriv *pmu);
void pmu_step_freq_up(struct PmuPriv *pmu);
void pmu_restore_clocks(struct PmuPriv *pmu);
unsigned int pmu_enter_sleep_mode(struct PmuPriv *pmu, unsigned int mode);
unsigned int pmu_rail0_on(void);
unsigned int pmu_rail1_on(void);
void pmu_set_rail_state(struct PmuPriv *pmu, unsigned int rail, unsigned int state);
void pmu_rails_off(struct PmuPriv *pmu);
unsigned int pmu_wakeup_source_name(unsigned int idx);
void pmu_set_direct_clock_reads(unsigned int val);
void mmio_bic_locked(volatile unsigned int *reg, unsigned int mask);
void mmio_orr_locked(volatile unsigned int *reg, unsigned int mask);
void pmu_install_sleep_code(unsigned char *dst, unsigned char *end);
unsigned int clock_read_apb(void);
unsigned int clock_read_ahb(void);
unsigned int clock_read_cpu(void);
void pmu_nop_1(void);
void pmu_nop_2(void);
int pmu_select_pll_idx(struct PmuPriv *pmu, int idx);

#endif /* PMU_H */
