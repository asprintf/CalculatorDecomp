#ifndef SERIAL_FLASH_H
#define SERIAL_FLASH_H

/* Serial Flash Controller driver (16): FIFO transfers and commands. */

struct SerialFlashCtx;
struct SerialWrap;

/* One flash command. struct SpiDesc (spi_nand.h) is the same 20 bytes, filled by spi_nand_build_cmd. */
struct SfcCmd {
    unsigned int addr;
    unsigned char addr_len;
    unsigned char dummy_cycles;
    unsigned char opcode_len;
    unsigned char continuous;
    unsigned int data_len;
    unsigned char write;
    unsigned char read_status;
    unsigned char status_mode;
    unsigned char dtr;
    unsigned char io_mode;        /* 0 = serial, 2 = quad */
    unsigned char chip_select;
    unsigned char continue_code;
    unsigned char opcode;
};

void sfc_set_xip(struct SerialFlashCtx *ctx, int en);
unsigned int sfc_rx_ready(struct SerialWrap *s);
unsigned int sfc_tx_ready(struct SerialWrap *s);
unsigned int sfc_cmd_complete(struct SerialWrap *s);
void sfc_abort(struct SerialFlashCtx *ctx);
int sfc_reset(void *ctx);
int sfc_wait_cmd_complete(struct SerialFlashCtx *ctx, unsigned int ms);
int sfc_start_cmd(unsigned int *ctx, struct SfcCmd cfg, unsigned int wait_flag);
int sfc_read_flash_status(unsigned int *ctx, struct SfcCmd cfg, unsigned int wait_flag);
int sfc_wait_rx_ready(void *ctx);
int sfc_read_data(unsigned int *ctx, struct SfcCmd cfg, unsigned int *buf, unsigned int count, unsigned int flag);
int sfc_wait_tx_ready(void *ctx);
int sfc_write_data(unsigned int *ctx, struct SfcCmd cfg, unsigned int *buf, unsigned int count, unsigned int flag);

#endif /* SERIAL_FLASH_H */
