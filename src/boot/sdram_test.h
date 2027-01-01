#ifndef SDRAM_TEST_H
#define SDRAM_TEST_H

/* SDRAM tests: data bus, address lines and pattern. */

int sdram_data_bus_test(int walk_ones);
unsigned char bit_length_u32(unsigned int x);
int sdram_addr_bus_test(unsigned int base);
unsigned int boot_clear_sdram(unsigned int *start, unsigned int *end, unsigned int word_stride);
void sdram_write_pattern(unsigned int stride_mult);
int sdram_verify_pattern(unsigned int step_units);
signed char sdram_run_memtest(void);
unsigned int sdram_addr_pattern(int bit, int set_bit);

#endif /* SDRAM_TEST_H */
