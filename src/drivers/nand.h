#ifndef NAND_H
#define NAND_H

unsigned int nand_map_get(unsigned int idx);
void nand_map_set(unsigned int idx, unsigned int val);
int nand_read_spare_pages(unsigned int *req, unsigned int arg1);
void nand_spare_gather(const unsigned char *spare, unsigned char *dst, unsigned int len, unsigned int flags);
void nand_spare_scatter(unsigned char *spare, const unsigned char *src, unsigned int len, unsigned int flags);
unsigned int nand_stats_get(unsigned int idx);
void nand_stats_latch(void);

int nand_read_pages_retry(unsigned int addr, unsigned char *data_out, unsigned char *spare_out,
                          unsigned short *count_io, unsigned int arg4);
int nand_write_pages_spare(unsigned int flags, unsigned int addr, const unsigned char *data,
                           const unsigned char *spare, unsigned int spare_stride,
                           unsigned short *count_io, unsigned int arg6);
int nand_read_pages_spare_retry(unsigned int flags, unsigned int addr, unsigned char *data_out,
                                unsigned char *spare_out, unsigned int spare_stride,
                                unsigned short *count_io, unsigned int arg6);

#endif /* NAND_H */
