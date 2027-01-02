#ifndef TUNING_H
#define TUNING_H

/* Tuning Data driver (26): values measured in the factory, 8 entries of 8 bytes. The ADC driver uses them as
   the calibration of its channels. Unwritten entries are 0xFF. */

#define TUNING_ENTRIES     8
#define TUNING_ENTRY_SIZE  8
#define TUNING_SIZE        (TUNING_ENTRIES * TUNING_ENTRY_SIZE)

struct DrvReq;
struct NuDriver;
struct Driver;

/* driver */
void tuning_erase(unsigned char *data);
void tuning_load(unsigned char *data);
int tuning_save(unsigned char *data);
int tuning_set_entry(unsigned char *data, int idx, const void *entry);
void tuning_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);

/* client */
void tuning_reset_handle(void);
struct Driver *tuning_get_handle(void);
int tuning_ioctl(struct DrvReq *req);
int tuning_cmd_set_entry(int idx, const void *entry);
int tuning_cmd_read(void *data);
int tuning_cmd_save(void);
int tuning_cmd_load(void);

#endif /* TUNING_H */
