/* CFLAGS: -Os -fno-strict-aliasing */
/* SDRAM bus, address-line, and pattern tests (0x0000EBE4..0x0000EE90). */

extern unsigned char g_sdram_base[];
extern unsigned char g_sdram_end[];
extern int bit_length_u32(unsigned int x);
extern void *memcpy_thunk(void *dst, const void *src, unsigned int n);
extern int memcmp(const void *a, const void *b, unsigned int n);
extern unsigned int mmu_set_l1_section(unsigned int va, unsigned int entry);
extern unsigned int rtos_get_clock(void);

/* 0x0000EBE4: 16-bit walking-1 / walking-0 SDRAM data bus test at 0x10000000. */
int sdram_data_bus_test(int walk_ones)
{
    volatile unsigned short *p = (volatile unsigned short *)g_sdram_base;
    unsigned int bit = 1;

    while (bit != 0x10000u) {
        unsigned short pat = walk_ones ? (unsigned short)bit : (unsigned short)(~bit);
        *p = pat;
        if (*p != pat)
            return 0;
        bit <<= 1;
    }
    return 1;
}

/* 0x0000EC40: compute SDRAM address-line test address. */
unsigned int sdram_addr_pattern(int bit, int set_bit)
{
    unsigned int off = set_bit ? (1u << bit) : ~(1u << bit);
    return (off & 0x00FFFFFEu) + (unsigned int)g_sdram_base;
}

/* 0x0000EC8C: SDRAM address-line walking test across 16 MB power-of-two offsets. */
int sdram_addr_bus_test(unsigned int base)
{
    unsigned char bits = (unsigned char)bit_length_u32(0x01000000u);
    unsigned short i, j;
    unsigned short fill;

    for (i = 0; (unsigned char)i < bits; i++)
        *(volatile unsigned short *)sdram_addr_pattern(i, base) = i;
    fill = 0xFFFFu;
    for (i = 0; i < bits; i++) {
        *(volatile unsigned short *)sdram_addr_pattern(i, base) = fill;
        for (j = 0; (unsigned char)j < bits; j++) {
            if (j != i && *(volatile unsigned short *)sdram_addr_pattern(j, base) != j)
                return 0;
        }
        fill--;
        *(volatile unsigned short *)sdram_addr_pattern(i, base) = i;
    }
    return 1;
}

/* 0x0000EDC4: copy 514-byte SDRAM pattern across [0x10000000..0x11000000) with stride. */
void sdram_write_pattern(unsigned int stride_mult)
{
    unsigned int rem = 0x01000000u;
    unsigned int chunk = 514u;
    unsigned char *p = g_sdram_base;
    unsigned int step = stride_mult * 514u;

    for (; p < g_sdram_end; p += step) {
        if (chunk >= rem)
            chunk = rem;
        memcpy_thunk(p, (const void *)0x00021088u, chunk);
        rem -= chunk;
    }
}

/* 0x0000EE20: verify 0x10000000..0x11000000 against ROM pattern at 0x00021088. */
int sdram_verify_pattern(unsigned int step_units)
{
    unsigned int rem = 0x01000000u;
    unsigned int chunk = 514u;
    unsigned char *p = g_sdram_base;
    unsigned int step = step_units * 514u;

    for (; p < g_sdram_end; p += step) {
        if (chunk >= rem)
            chunk = rem;
        if (memcmp(p, (const void *)0x00021088u, chunk) != 0)
            return 0;
        rem -= chunk;
    }
    return 1;
}

/* 0x0000EE90: run SDRAM bus, address-line, and pattern tests across 16 MB with temp MMU remap. */
signed char sdram_run_memtest(void)
{
    unsigned int saved[16];
    unsigned int i;
    unsigned int va;
    signed char rc = 0;

    va = (unsigned int)g_sdram_base;
    for (i = 0u; i < 16u; i++) {
        saved[i] = mmu_set_l1_section(va, ((va >> 20) << 20) | 0xC12u);
        va += 0x100000u;
    }
    rtos_get_clock();
    if (!sdram_data_bus_test(1)) {
        rc = -1;
    } else if (!sdram_data_bus_test(0)) {
        rc = -2;
    } else {
        rtos_get_clock();
        rtos_get_clock();
        if (!sdram_addr_bus_test(1u)) {
            rc = -3;
        } else if (!sdram_addr_bus_test(0u)) {
            rc = -4;
        } else {
            rtos_get_clock();
            rtos_get_clock();
            sdram_write_pattern(19);
            rtos_get_clock();
            rtos_get_clock();
            if (!sdram_verify_pattern(19u))
                rc = -5;
            else
                rtos_get_clock();
        }
    }
    va = (unsigned int)g_sdram_base;
    for (i = 0u; i < 16u; i++) {
        mmu_set_l1_section(va, saved[i]);
        va += 0x100000u;
    }
    return rc;
}
