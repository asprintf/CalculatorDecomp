#ifndef FILESYSTEM_H
#define FILESYSTEM_H

/* File systems. */

int filesystem_init(int arg);

/* mount a ZIP file in memory as a read-only drive, "A" to "Z". Returns 0 if that fails. */
int zip_drive_mount(const char *drive, const char *label, const void *zip, unsigned int len);
void zip_drive_unmount(const char *drive);

#endif /* FILESYSTEM_H */
