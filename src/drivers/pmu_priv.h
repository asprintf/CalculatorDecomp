#ifndef PMU_PRIV_H
#define PMU_PRIV_H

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

#endif /* PMU_PRIV_H */
