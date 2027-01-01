#ifndef SPI_NAND_H
#define SPI_NAND_H

/* Serial NAND chip access: page and spare transfers, ECC status, bad blocks, erase. */

struct NandSpareReq;
struct SfcCmd;

void spi_nand_build_cmd(struct SfcCmd *out, unsigned char op, unsigned int addr, unsigned int len);
unsigned int nand_page_number(unsigned int n);
unsigned int spi_nand_read_status_ecc(void);
int spi_nand_unlock_blocks(void);
unsigned int nand_plane_select(unsigned int n);
int spi_nand_wait_ready(unsigned int timeout);
int nand_write_spare_pages(struct NandSpareReq *req, unsigned int flags);
int spi_nand_read_page_bytes(unsigned int addr, void *buf, unsigned int col, unsigned int len, int quad);
int spi_nand_read_spare_bytes(unsigned int addr, void *buf, unsigned short off, unsigned int len, int quad);
int nand_get_oob_wear_state(unsigned int unused, unsigned int addr, unsigned int *out, unsigned int arg3);
int spi_nand_read_full_page(unsigned int addr, void *buf, int quad);
int spi_nand_read_otp_page1(void *buf);
int spi_nand_program_page(unsigned int addr, unsigned int data, unsigned char *oob, unsigned int magic, int mode);
int spi_nand_read_page_ecc(unsigned int addr, void *buf, unsigned int unused, int quad);
int nand_read_pages_retry(unsigned int addr, unsigned char *data_out, unsigned char *spare_out,
                          unsigned short *count_io, unsigned int arg4);
void nand_spare_scatter(unsigned char *spare, const unsigned char *src, unsigned int len, unsigned int flags);
int nand_write_pages_spare(unsigned int flags, unsigned int addr, const unsigned char *data,
                           const unsigned char *spare, unsigned int spare_stride,
                           unsigned short *count_io, unsigned int arg6);
void nand_spare_gather(const unsigned char *spare, unsigned char *dst, unsigned int len, unsigned int flags);
int nand_read_spare_pages(struct NandSpareReq *req, unsigned int arg1);
int nand_read_pages_spare_retry(unsigned int flags, unsigned int addr, unsigned char *data_out,
                                unsigned char *spare_out, unsigned int spare_stride,
                                unsigned short *count_io, unsigned int arg6);
int nand_is_bad_block(unsigned int unused, unsigned int addr, unsigned int arg2);
unsigned int nand_print_bad_blocks(unsigned int arg);
int nand_erase_block(unsigned int tag, unsigned int addr, unsigned int arg2);
int nand_erase_blocks(unsigned int tag, unsigned int addr, unsigned int count, unsigned int arg3);
int spi_nand_write_spare_page(unsigned int addr, unsigned char *buf, int quad, unsigned int tag);
int spi_nand_reset(void);

#endif /* SPI_NAND_H */
