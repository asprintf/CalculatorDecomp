#ifndef CRC32_H
#define CRC32_H

/* CRC-32. */

unsigned int crc32_init(void);
unsigned int crc32_finish(unsigned int crc);
unsigned int crc32_update_byte(unsigned int crc, unsigned char b);
unsigned int crc32_buf_strided(const unsigned char *buf, unsigned int len, unsigned int stride);

#endif /* CRC32_H */
