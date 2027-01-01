#ifndef SERIAL_FLASH_CLIENT_H
#define SERIAL_FLASH_CLIENT_H

/* Client wrappers for the Serial Flash Controller (16). */

#include "serial_flash.h"

struct SfcInfo;

struct Driver;

struct Driver *sfc_get_handle(void);
int sfc_cmd_xip_on(void);
int sfc_cmd_read_flash_status(struct SfcCmd cmd, unsigned char *status, unsigned int ms);
int sfc_cmd_read_data(struct SfcCmd cmd, void *buf, unsigned int len, unsigned int ms);
int sfc_cmd_write_data(struct SfcCmd cmd, const void *buf, unsigned int len, unsigned int ms);
int sfc_cmd_start(struct SfcCmd cmd, unsigned int ms);
int sfc_cmd_xip_off(void);
int sfc_cmd_read_info(struct SfcInfo *out);

#endif /* SERIAL_FLASH_CLIENT_H */
