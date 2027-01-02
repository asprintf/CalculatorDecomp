#ifndef DRIVES_H
#define DRIVES_H

#include "flash_dev.h"

/* Drives with ZIPFS and LOGFS. A drive is a letter, "A" to "Z". Unless noted, functions return 1 if it worked and 0 if
   not. */

/* a zip in memory */
int zip_drive_mount(const char *drive, const char *label, const void *zip, unsigned int len);
void zip_drive_unmount(const char *drive);

/* a zip file of another drive */
int zip_file_drive_mount(const char *drive, const char *path);
void zip_file_drive_unmount(const char *drive);

/* The flash partition of the OS has two drives: the OS (ZIPFS) and the log (LOGFS). */
int os_flash_create_devices(void);      /* 0 or a negative error */
void os_flash_remove_devices(void);

int os_drive_mount(void);
void os_drive_unmount(void);
int os_drive_format_memory(const void *zip, unsigned int size);
int os_drive_format_file(const char *path);
int os_drive_erase(void);                       /* 0 or a negative error */
int os_drive_set_blocks(unsigned int blocks);   /* the log gets the rest. 0 or a negative error */
unsigned int os_drive_blocks_for_zip(const char *path);     /* 0 if the file is not there */

int log_drive_mount(void);
void log_drive_unmount(void);
int log_drive_format(void);
unsigned int log_drive_get_free(void);          /* clusters */

/* A drive with ZIPFS on any flash partition. dev_name: three letters for its devices. */
int flash_drive_mount(const char *drive, const char *dev_name, const char *label, int nand_part, unsigned int blocks);
void flash_drive_unmount(const char *drive, const char *dev_name);
void flash_drive_erase(const char *drive, const char *dev_name, const char *label, int nand_part, unsigned int blocks);
int flash_drive_format_memory(const char *drive, const char *dev_name, const char *label, int nand_part,
                              unsigned int blocks, const void *zip, unsigned int size);
int flash_drive_format_file(const char *drive, const char *dev_name, const char *label, int nand_part,
                            unsigned int blocks, const char *path);

/* name: of the new device, its first three letters are the name of the device for the whole partition. 0 or a negative
   error */
int flash_drive_create_devices(const char *name, int nand_part, const struct FlashDevPart *part);

#endif /* DRIVES_H */
