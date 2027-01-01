/* SPI-NAND command descriptor and its builder. */
#ifndef SPI_NAND_H
#define SPI_NAND_H

struct SpiDesc {
    unsigned int w[5];
};

void spi_nand_build_cmd(struct SpiDesc *desc, unsigned char op, unsigned int arg0, unsigned int arg2);

int drv16_cmd_3e9(struct SpiDesc desc, unsigned int a6);
int drv16_cmd_3ea(struct SpiDesc desc, void *buf, unsigned int a7, unsigned int a8);
int drv16_cmd_3eb(struct SpiDesc desc, unsigned char *a6, unsigned int a7);
int drv16_cmd_3ec(struct SpiDesc desc, const void *buf, unsigned int a7, unsigned int a8);

#endif /* SPI_NAND_H */
