#ifndef PMU_H
#define PMU_H

/* Aladdin PMU driver (15): clocks, sleep and wake-up. */

struct AladdinPmu {
    unsigned int wakeup_reason;  /* +0x000: R/W1C wakeup reason */
    unsigned int pad0[1];        /* +0x004 */
    unsigned int reg_008;        /* +0x008 */
    unsigned int pad0b[5];       /* +0x00C..0x01F */
    unsigned int ctrl;           /* +0x020: bit 1 = sleep & reset at 0x0 */
    unsigned int pad1[3];        /* +0x024..0x02F */
    unsigned int clk_trig;       /* +0x030: clocks? triggers interrupt */
    unsigned int pad2[7];        /* +0x034..0x04F */
    unsigned int periph_disable; /* +0x050: disable bus access to peripherals */
    unsigned int pad3[3];        /* +0x054..0x05F */
    unsigned int periph_dis2;    /* +0x060: secondary disable register? */
    unsigned int pad4[24];       /* +0x064..0x0C3 */
    unsigned int reg_0c4;        /* +0x0C4: unknown (W) */
    unsigned int pad5[462];      /* +0x0C8..0x7FF */
    unsigned int reg_800;        /* +0x800: unknown (R/W) */
    unsigned int reg_804;        /* +0x804: unknown (R/W) */
    unsigned int efuse0;         /* +0x808: efuse value (R) */
    unsigned int efuse1;         /* +0x80C: efuse value (R) */
    unsigned int reg_810;        /* +0x810 */
    unsigned int pad6[1];        /* +0x814 */
    unsigned int reg_818;        /* +0x818 */
    unsigned int pad6b[5];       /* +0x81C..0x82F */
    unsigned int reg_830;        /* +0x830 */
    unsigned int reg_834;        /* +0x834 */
    unsigned int pad6c[6];       /* +0x838..0x84F */
    unsigned int reg_850;        /* +0x850 */
    unsigned int reg_854;        /* +0x854 */
    unsigned int reg_858;        /* +0x858 */
};

struct PmuFreqEntry {
    unsigned int min_freq;
    unsigned int pad1;
    unsigned int pad2;
};

struct PmuPllEntry {
    unsigned int en;
    unsigned int div;
    unsigned int pad[2];
    unsigned int flag;
};

struct PmuFreqTbl {
    struct PmuFreqEntry entries[6];
    struct PmuPllEntry pll[14];
};

extern volatile struct AladdinPmu g_pmu;
extern const struct PmuFreqTbl g_pmu_freq_tbl;
extern const unsigned int g_pmu_wakeup_names[17];
extern unsigned long long g_idle_ticks_mode9;

unsigned int pmu_calc_pll_freq(unsigned int cfg);
unsigned int pmu_get_clock_freq(unsigned int sel);
int pmu_periph_is_off(const unsigned char *map, int idx);
int pmu_rail0_is_ready(void);
int pmu_rail1_is_ready(void);
unsigned char pmu_get_rail_state(const unsigned char *base, int idx);
unsigned char pmu_find_wakeup_source(const unsigned char *map);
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
void pmu_set_830_834_field(int unused, int sel, const unsigned char *cfg);
void pmu_prepare_sleep(void);
int pmu_get_busy_level(const unsigned char *p);
void pmu_periph_off(const unsigned char *map, int idx);
void pmu_wakeup_disable(unsigned int base, int a2);
void pmu_periph_on(const unsigned char *map, int idx);
void pmu_wakeup_enable(unsigned int base, int idx);
void pmu_wakeup_ack(const unsigned char *map, int idx);
void pmu_set_818_bit4(int unused, int on);
void pmu_rail0_off(void);
void pmu_rail1_off(void);
void pmu_set_mode(unsigned char *obj, unsigned char mode);
unsigned int pmu_step_clk_div(unsigned int ctx, int up);
void pmu_transition_band(unsigned int ctx, int idx);
int pmu_apply_pending_freq(unsigned int ctx);
void pmu_step_freq_down(unsigned int ctx);
void pmu_step_freq_up(unsigned int ctx);
void pmu_restore_clocks(unsigned int ctx);
unsigned int pmu_enter_sleep_mode(unsigned int ctx, unsigned int mode);
unsigned int pmu_rail0_on(void);
unsigned int pmu_rail1_on(void);
void pmu_set_rail_state(unsigned char *obj, unsigned int rail, unsigned int state);
void pmu_rails_off(unsigned char *ctx);
unsigned int pmu_wakeup_source_name(unsigned int idx);
void pmu_set_direct_clock_reads(unsigned int val);
void mmio_bic_locked(volatile unsigned int *reg, unsigned int mask);
void mmio_orr_locked(volatile unsigned int *reg, unsigned int mask);
void pmu_install_sleep_code(void *dst, void *end);
unsigned int clock_read_apb(void);
unsigned int clock_read_ahb(void);
unsigned int clock_read_cpu(void);


#endif /* PMU_H */
