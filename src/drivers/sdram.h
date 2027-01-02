#ifndef SDRAM_H
#define SDRAM_H

/* MEMC-FTDDR3030 driver (22): SDRAM controller setup and size. */

struct DrvReq;
struct Driver;

unsigned int sdram_bank_size_mb(unsigned int idx);
unsigned int sdram_total_size(void);
int sdram_init_done(void *unused);
void sdram_set_init_table(const struct Driver *drv, unsigned int count, const void *src);
void sdram_replay_init_table(int mode);
struct Driver *sdram_get_handle(void);
int sdram_ioctl(struct DrvReq *req);
unsigned int sdram_cmd_get_size_mb(void);
void sdram_cmd_init(unsigned int val);
void sdram_cmd_set_init_table(unsigned int count, const void *table);
unsigned int sdram_size_mb_cx2(void);
int sdram_size_mb_ctrl(void);     /* boot loader only */
unsigned int sdram_cmd_get_size_bytes(void);
void sdram_cmd_get_init_table(unsigned int val);
unsigned int sdram_cmd_get_init_count(void);

#endif /* SDRAM_H */
