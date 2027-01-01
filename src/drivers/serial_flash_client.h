#ifndef SERIAL_FLASH_CLIENT_H
#define SERIAL_FLASH_CLIENT_H

/* Client wrappers for the Serial Flash Controller (16). */

#include "spi_nand.h"

void *sfc_get_handle(void);
int sfc_cmd_xip_on(void);
int sfc_cmd_read_flash_status(struct SpiDesc desc, unsigned char *a6, unsigned int a7);
int sfc_cmd_read_data(struct SpiDesc desc, void *buf, unsigned int a7, unsigned int a8);
int sfc_cmd_write_data(struct SpiDesc desc, const void *buf, unsigned int a7, unsigned int a8);
int sfc_cmd_start(struct SpiDesc desc, unsigned int a6);

#endif /* SERIAL_FLASH_CLIENT_H */
