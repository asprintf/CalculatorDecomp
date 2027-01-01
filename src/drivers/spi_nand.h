/* SPI-NAND command descriptor and its builder. */
#ifndef SPI_NAND_H
#define SPI_NAND_H

struct SpiDesc {
    unsigned int w[5];
};

void spi_nand_build_cmd(struct SpiDesc *desc, unsigned char op, unsigned int arg0, unsigned int arg2);

#endif /* SPI_NAND_H */
