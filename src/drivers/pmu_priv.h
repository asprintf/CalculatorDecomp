#ifndef PMU_PRIV_H
#define PMU_PRIV_H

/* Private data of the driver. */
#ifdef BOOTLOADER
#define PMU_STEP_LAST  9            /* the slowest step of the PLL tables */
#define PMU_STEP_OSC   10           /* run from the 24 MHz oscillator */
#define PMU_STEP_UP    11
#define PMU_STEP_DOWN  12
#define PMU_STEP_NONE  19

struct PmuPriv {
    unsigned char periph_bits[29];   /* +0x00: bit of each peripheral (0x80 = periph_en0, else periph_en1; 0xFF = none) */
    unsigned char wakeup_bits[PMU_WAKEUP_SOURCES];   /* +0x1D: bit of each wake-up source (0xFF = none) */
    unsigned char unused[29];        /* +0x2F */
    unsigned int saved_int_enable;   /* +0x4C: interrupts enabled before a suspend */
    unsigned int wakeup_enable;      /* +0x50: last value written to PMU->wakeup_enable */
    unsigned int wakeup_enable_c4;   /* +0x54: value for PMU->reg_c4 */
    unsigned int pad_58[4];          /* +0x58 */
    unsigned int saved_pll;          /* +0x68: PLL setting from before the clock was slowed down */
    unsigned char freq_step;         /* +0x6C: frequency step in use, PMU_STEP_NONE if not one of the table */
    int extra_steps;                 /* +0x70: PLL steps taken beyond the first or last frequency step */
    unsigned char next_freq_step;    /* +0x74: step asked for, PMU_STEP_NONE = none */
    unsigned char rail_state[2];     /* +0x75: 0 = on, 1 or 2 = off */
};

/* Memory timing for PLL frequencies below max_freq. */
struct PmuTiming {
    unsigned int max_freq;
    unsigned int read_delay;
    unsigned int refresh;
};

extern const struct PmuTiming g_pmu_timings[5];
extern const struct PmuPllEntry g_pmu_pll_tbl[];

/* entry points of the code in SRAM */
extern int (*g_sram_is_slowest)(void);
extern void (*g_sram_idle_slow)(void);
extern void (*g_sram_speed_up)(unsigned int pll, unsigned int read_delay, unsigned int refresh);
extern void (*g_sram_power_off)(void);
extern void (*g_sram_suspend)(void);
extern void (*g_sram_loop_forever)(void);
extern void (*g_sram_idle)(void);
extern void (*g_sram_idle_ddr_refresh)(void);
extern void (*g_sram_set_clock)(unsigned int pll, unsigned int read_delay, unsigned int refresh);
extern int (*g_sram_set_clock_ddr_refresh)(unsigned int read_delay, unsigned int pll, unsigned int refresh);

const struct PmuTiming *pmu_find_timing(unsigned int freq);
const struct PmuTiming *pmu_pll_idx_to_timing(int idx);
#else
#define PMU_STEP_LAST  5            /* the slowest step of the PLL tables */
#define PMU_STEP_OSC   6            /* run from the 24 MHz oscillator */
#define PMU_STEP_NONE  14

struct PmuPriv {
    unsigned char periph_bits[29];   /* +0x00: bit of each peripheral (0x80 = periph_en0, else periph_en1; 0xFF = none) */
    unsigned char wakeup_bits[17];   /* +0x1D: bit of each wake-up source (0xFF = none) */
    unsigned char unused[10];        /* +0x2E: 0, 1, 2, 3; not used here */
    unsigned int saved_int_enable;   /* +0x38: interrupts enabled before a suspend */
    unsigned int wakeup_enable;      /* +0x3C: last value written to PMU->wakeup_enable */
    unsigned int pad_40[4];          /* +0x40 */
    unsigned int saved_pll;          /* +0x50: PLL setting from before the clock was slowed down */
    unsigned char freq_step;         /* +0x54: frequency step in use, 14 if not one of the table */
    unsigned char next_freq_step;    /* +0x55: step asked for, 14 = none */
    unsigned char rail_state[2];     /* +0x56: 0 = on, 1 or 2 = off */
    unsigned int pad_58;             /* +0x58 */
};
#endif

#endif /* PMU_PRIV_H */
