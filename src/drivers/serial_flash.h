#ifndef SERIAL_FLASH_H
#define SERIAL_FLASH_H

/* Serial Flash Controller driver (16): FIFO transfers and commands. */

/* Registers of the Faraday FTSPI020 controller, as word indexes. */
#define SFC_CMD0          (0x00 / 4)    /* flash address */
#define SFC_CMD1          (0x04 / 4)    /* lengths of the address, dummy and opcode phases */
#define SFC_CMD2          (0x08 / 4)    /* data length */
#define SFC_CMD3          (0x0C / 4)    /* opcode, chip select and mode; writing it starts the command */
#define SFC_CTRL          (0x10 / 4)
#define SFC_STATUS        (0x18 / 4)
#define SFC_INT_CTRL      (0x20 / 4)
#define SFC_INT_STATUS    (0x24 / 4)    /* write 1 to clear */
#define SFC_FLASH_STATUS  (0x28 / 4)    /* status byte read from the flash chip */
#define SFC_REVISION      (0x50 / 4)
#define SFC_FEATURE       (0x54 / 4)    /* FIFO sizes and build options */
#define SFC_DATA          (0x100 / 4)   /* FIFO */

#define SFC_CTRL_CLK_DIV     0x00000003u
#define SFC_CTRL_CLK_MODE    0x00000010u
#define SFC_CTRL_ABORT       0x00000100u    /* reads 1 until the abort is done */
#define SFC_CTRL_XIP         0x00100000u

#define SFC_STATUS_TX_READY  0x1u
#define SFC_STATUS_RX_READY  0x2u

#define SFC_INT_CTRL_CMD_COMPLETE    0x2u
#define SFC_INT_STATUS_CMD_COMPLETE  0x1u

#define SFC_FEATURE_RX_FIFO_SIZE(f)  (((f) >> 8) & 0xFFu)
#define SFC_FEATURE_TX_FIFO_SIZE(f)  ((f) & 0xFFu)

struct SerialFlashPriv;

/* One flash command. */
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

/* Private data of the driver. */
struct SerialFlashPriv {
    volatile unsigned int *regs;                                                            /* +0x00 */
    unsigned int (*read_fifo)(struct SerialFlashPriv *sfc, void *dst, unsigned int len);    /* +0x04 */
    unsigned int (*write_fifo)(struct SerialFlashPriv *sfc, const void *src, unsigned int len); /* +0x08 */
    int (*write_cmd_regs)(struct SerialFlashPriv *sfc, unsigned int cmd0, unsigned int cmd1,
                          unsigned int cmd2, unsigned int cmd3);                            /* +0x0C */
    unsigned int pad_10[2];                                                                 /* +0x10 */
    int xip;                                                                                /* +0x18 */
    unsigned int clk_mode;                                                                  /* +0x1C */
    unsigned int clk_div;                                                                   /* +0x20 */
};

extern struct SerialFlashPriv g_serial_flash_priv;

void sfc_set_xip(struct SerialFlashPriv *sfc, int en);
int sfc_rx_ready(struct SerialFlashPriv *sfc);
int sfc_tx_ready(struct SerialFlashPriv *sfc);
int sfc_cmd_complete(struct SerialFlashPriv *sfc);
void sfc_abort(struct SerialFlashPriv *sfc);
int sfc_reset(struct SerialFlashPriv *sfc);
unsigned int sfc_read_fifo(struct SerialFlashPriv *sfc, void *dst, unsigned int len);
unsigned int sfc_write_fifo(struct SerialFlashPriv *sfc, const void *src, unsigned int len);
int sfc_write_cmd_regs(struct SerialFlashPriv *sfc, unsigned int cmd0, unsigned int cmd1, unsigned int cmd2,
                       unsigned int cmd3);
int sfc_wait_cmd_complete(struct SerialFlashPriv *sfc, unsigned int ms);
int sfc_start_cmd(struct SerialFlashPriv *sfc, struct SfcCmd cfg, unsigned int ms);
int sfc_read_flash_status(struct SerialFlashPriv *sfc, struct SfcCmd cfg, unsigned int ms);
int sfc_wait_rx_ready(struct SerialFlashPriv *sfc);
int sfc_read_data(struct SerialFlashPriv *sfc, struct SfcCmd cfg, unsigned int *buf, unsigned int count, unsigned int ms);
int sfc_wait_tx_ready(struct SerialFlashPriv *sfc);
int sfc_write_data(struct SerialFlashPriv *sfc, struct SfcCmd cfg, unsigned int *buf, unsigned int count, unsigned int ms);

struct SfcInfo;

void sfc_read_info(struct SerialFlashPriv *sfc, struct SfcInfo *out);
void sfc_set_clk_mode(struct SerialFlashPriv *sfc);
void sfc_set_clk_div(struct SerialFlashPriv *sfc);

#endif /* SERIAL_FLASH_H */
