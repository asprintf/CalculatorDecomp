#ifndef SDRAM_H
#define SDRAM_H

/* MEMC-FTDDR3030 driver (22): SDRAM controller setup and size. */

struct DrvReq;

unsigned int get_table_3a40(unsigned int idx);
unsigned int sdram_total_size(void);
int sdram_get_reg4_bit8(void *unused);
void sdram_set_init_table(const unsigned int *ctx, unsigned int count, const void *src);
void sdram_replay_init_table(int mode);
void *drv_get_handle_22(void);
int drv_ioctl_22(struct DrvReq *req);
unsigned int drv22_get_u32_3ed(void);
void drv22_set_u32_3ec(unsigned int val);
void drv22_set_pair_3e9(unsigned int a, unsigned int b);
unsigned int model_init(void);

#endif /* SDRAM_H */
