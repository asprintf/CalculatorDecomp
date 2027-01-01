#ifndef DRV_TABLE_H
#define DRV_TABLE_H

/* Private data layouts and driver entry points used by the device table (drv_table.c). */

#include "drv.h"

struct GpioPriv { unsigned char *pin_map; unsigned int base; unsigned int field_08; };
struct MfDataPriv { unsigned int *state; unsigned int *defaults; unsigned int field_08; };
struct PmuPriv { unsigned char map[52]; unsigned int words[10]; };

struct SerialPriv {
    unsigned int base;          /* +0x00 */
    unsigned int irq;           /* +0x04 */
    unsigned int pad_08[29];    /* +0x08 */
    unsigned int tx_size;       /* +0x7C */
    unsigned int rx_size;       /* +0x80 */
    unsigned int pad_84;        /* +0x84 */
    unsigned int field_88;      /* +0x88 */
    unsigned int baud;          /* +0x8C */
    unsigned int line_ctrl;     /* +0x90 */
    unsigned int pad_94[6];     /* +0x94 */
};

extern struct GpioPriv g_gpio_priv;
extern struct MfDataPriv g_mf_data_priv;
extern struct PmuPriv g_pmu_priv;
extern struct SerialPriv g_serial1_priv, g_serial2_priv;
extern unsigned int g_nand_priv[], g_ptt_data_priv[], g_mf_data_state[];

int cx2_nand_hw_probe(struct Driver *drv);
void crypt_sha_drv_ioctl();
void efuse_drv_ioctl();
void gpio_drv_ioctl();
void mf_data_drv_ioctl();
void nand_drv_ioctl();
void nand_part_drv_ioctl();
void ptt_drv_ioctl();
void pmu_drv_ioctl();
void sdram_drv_ioctl();
void serial_drv_ioctl();
void timer_drv_ioctl();
void sfc_drv_ioctl();

#endif
