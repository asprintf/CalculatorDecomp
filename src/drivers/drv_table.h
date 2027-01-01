#ifndef DRV_TABLE_H
#define DRV_TABLE_H

/* Driver descriptor and private data layouts used by the device table (src/drivers/drv_table.c).
   The driver entry points are declared without parameters: the table stores them untyped. */

typedef void (*DrvFn)();

struct Driver {
    DrvFn init;                 /* +0x00 */
    DrvFn close;                /* +0x04 */
    DrvFn present;              /* +0x08: returns 1 if the hardware exists */
    unsigned int registered;    /* +0x0C */
    unsigned int is_open;       /* +0x10 */
    unsigned int pad_14[14];    /* +0x14: Nucleus driver block and open arguments */
    void *priv;                 /* +0x4C */
    unsigned int pad_50[3];     /* +0x50 */
    unsigned int field_5c;      /* +0x5C */
    unsigned int field_60;      /* +0x60 */
    unsigned int id;            /* +0x64 */
    unsigned int sub_id;        /* +0x68 */
    const char *name;           /* +0x6C */
    DrvFn ioctl;                /* +0x70 */
    unsigned int pad_74[4];     /* +0x74 */
    unsigned int base;          /* +0x84: register base (serial ports only) */
};

struct GpioPriv { unsigned char *pin_map; unsigned int base; unsigned int field_08; };
struct MfDataPriv { unsigned int *state; unsigned int *defaults; unsigned int field_08; };
struct PmuPriv { unsigned char map[52]; unsigned int words[10]; };

struct SerialPriv {
    unsigned int base;          /* +0x00 */
    unsigned int irq;           /* +0x04 */
    unsigned int pad_08[29];    /* +0x08 */
    unsigned int rx_size;       /* +0x7C */
    unsigned int tx_size;       /* +0x80 */
    unsigned int pad_84;        /* +0x84 */
    unsigned int field_88;      /* +0x88 */
    unsigned int baud;          /* +0x8C */
    unsigned int line_ctrl;     /* +0x90 */
    unsigned int pad_94[6];     /* +0x94 */
};

struct SerialFlashPriv {
    unsigned int base;
    DrvFn read_cb, write_cb, set_regs_cb;
    unsigned int words[5];
};

extern struct GpioPriv g_gpio_priv;
extern struct MfDataPriv g_mf_data_priv;
extern struct PmuPriv g_pmu_priv;
extern struct SerialPriv g_serial1_priv, g_serial2_priv;
extern struct SerialFlashPriv g_serial_flash_priv;
extern unsigned int g_nand_priv[], g_ptt_data_priv[], g_mf_data_state[];

void crypt_sha_drv_ioctl();
void cx2_nand_hw_probe();
void drv_close();
void drv_register_and_init();
void efuse_drv_ioctl();
void gpio_drv_ioctl();
void mf_data_drv_ioctl();
void nand_drv_ioctl();
void nand_stats_drv_ioctl();
void nvlog_drv_ioctl();
void pmu_drv_ioctl();
void return_one();
void sdram_drv_ioctl();
void serial_drv_ioctl();
void thunk_is_model_cx2();
void timer_drv_ioctl();
void uart_drv_ioctl();
void uart_read_fifo_cb();
void uart_set_regs_cb();
void uart_write_fifo_cb();

#endif
