/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* SDRAM tests: data bus, address lines and pattern. */

#include "sdram_test.h"
#include "libc.h"
#include "mmu.h"
#include "nucleus/nucleus.h"
#include "uart.h"

/* Declared here, not taken from startup.h: sdram_verify_pattern stops matching with more declarations. */
extern unsigned char g_sdram_base[];

extern const unsigned char g_sdram_test_pattern[];
extern unsigned char g_sdram_end[];

/* 16-bit walking-1 / walking-0 SDRAM data bus test at 0x10000000. */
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

/* compute SDRAM address-line test address. */
unsigned int sdram_addr_pattern(int bit, int set_bit)
{
    unsigned int off = set_bit ? (1u << bit) : ~(1u << bit);
    return (off & 0x00FFFFFEu) + (unsigned int)g_sdram_base;
}

/* floor(log2(x)) (0 for x == 0 or 1). */
unsigned char bit_length_u32(unsigned int x)
{
    unsigned char n = 0;

    while ((x >>= 1) != 0)
        n++;
    return n;
}

/* SDRAM address-line walking test across 16 MB power-of-two offsets. */
int sdram_addr_bus_test(unsigned int base)
{
    unsigned char bits = bit_length_u32(0x01000000u);
    unsigned int i;
    unsigned char j;
    unsigned short skip_val, val;

    /* Write each address line's own number to its test address. */
    for (j = 0, val = 0; j < bits; j++, val++)
        *(volatile unsigned short *)sdram_addr_pattern(j, base) = val;

    /* Invert one location at a time; all the others must keep their number. */
    for (i = 0, skip_val = 0; i < bits; i++, skip_val++) {
        *(volatile unsigned short *)sdram_addr_pattern(i, base) = ~skip_val;
        for (j = 0, val = 0; j < bits; j++, val++) {
            if (j != i && *(volatile unsigned short *)sdram_addr_pattern(j, base) != val)
                return 0;
        }
        *(volatile unsigned short *)sdram_addr_pattern(i, base) = skip_val;
    }
    return 1;
}

/* clear SDRAM word range [start, end) with word stride, returning ticks. */
unsigned int boot_clear_sdram(unsigned int *start, unsigned int *end, unsigned int word_stride)
{
    unsigned int t0;
    unsigned int t1;

    console_printf("Clearing SDRAM...");
    t0 = TMT_Retrieve_Clock();
    while (start < end) {
        *start = 0u;
        start += word_stride;
    }
    t1 = TMT_Retrieve_Clock();
    console_printf("Done.\r\n");
    return t1 - t0;
}

/* copy 514-byte SDRAM pattern across [0x10000000..0x11000000) with stride. */
void sdram_write_pattern(unsigned int stride_mult)
{
    unsigned int rem = 0x01000000u;
    unsigned int chunk = 514u;
    unsigned char *p = g_sdram_base;
    unsigned int step = stride_mult * 514u;

    for (; p < g_sdram_end; p += step) {
        if (chunk >= rem)
            chunk = rem;
        memcpy(p, g_sdram_test_pattern, chunk);
        rem -= chunk;
    }
}

/* verify 0x10000000..0x11000000 against g_sdram_test_pattern. */
int sdram_verify_pattern(unsigned int step_units)
{
    unsigned int rem = 0x01000000u;
    unsigned int chunk = 514u;
    unsigned char *p = g_sdram_base;
    unsigned int step = step_units * 514u;

    for (; p < g_sdram_end; p += step) {
        if (chunk >= rem)
            chunk = rem;
        if (memcmp(p, g_sdram_test_pattern, chunk) != 0)
            return 0;
        rem -= chunk;
    }
    return 1;
}

/* run SDRAM bus, address-line, and pattern tests across 16 MB with temp MMU remap. */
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
    TMT_Retrieve_Clock();
    if (!sdram_data_bus_test(1)) {
        rc = -1;
    } else if (!sdram_data_bus_test(0)) {
        rc = -2;
    } else {
        TMT_Retrieve_Clock();
        TMT_Retrieve_Clock();
        if (!sdram_addr_bus_test(1u)) {
            rc = -3;
        } else if (!sdram_addr_bus_test(0u)) {
            rc = -4;
        } else {
            TMT_Retrieve_Clock();
            TMT_Retrieve_Clock();
            sdram_write_pattern(19);
            TMT_Retrieve_Clock();
            TMT_Retrieve_Clock();
            if (!sdram_verify_pattern(19u))
                rc = -5;
            else
                TMT_Retrieve_Clock();
        }
    }
    va = (unsigned int)g_sdram_base;
    for (i = 0u; i < 16u; i++) {
        mmu_set_l1_section(va, saved[i]);
        va += 0x100000u;
    }
    return rc;
}
