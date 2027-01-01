#ifndef DRV_TABLE_H
#define DRV_TABLE_H

/* Private data layouts and driver entry points used by the device table (drv_table.c). */

#include "drv.h"

struct GpioPriv;
struct MfDataPriv { unsigned int *state; unsigned int *defaults; unsigned int field_08; };
struct PmuPriv;
struct NandPriv;

struct SerialPriv;

extern struct GpioPriv g_gpio_priv;
extern struct MfDataPriv g_mf_data_priv;
extern struct PmuPriv g_pmu_priv;
extern struct SerialPriv g_serial1_priv, g_serial2_priv;
extern struct NandPriv g_nand_priv;
extern unsigned int g_ptt_data_priv[], g_mf_data_state[];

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
