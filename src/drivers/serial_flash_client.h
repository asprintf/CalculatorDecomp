#ifndef SERIAL_FLASH_CLIENT_H
#define SERIAL_FLASH_CLIENT_H

/* Client wrappers for the Serial Flash Controller (16). */

#include "spi_nand.h"

void *drv_get_handle_16(void);
int drv16_cmd_3ed(void);
int drv16_cmd_3eb(struct SpiDesc desc, unsigned char *a6, unsigned int a7);
int drv16_cmd_3ea(struct SpiDesc desc, void *buf, unsigned int a7, unsigned int a8);
int drv16_cmd_3ec(struct SpiDesc desc, const void *buf, unsigned int a7, unsigned int a8);
int drv16_cmd_3e9(struct SpiDesc desc, unsigned int a6);

#endif /* SERIAL_FLASH_CLIENT_H */
