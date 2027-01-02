#ifndef SPI_H
#define SPI_H

/* SPI driver (10): port 0 is the LCD panel, port 1 the cradle. */

struct DrvReq;
struct NuDriver;
struct Driver;

/* Faraday FTSSP010 */
#define SPI_REG(base, offset)  (*(volatile unsigned int *)((base) + (offset)))

#define SPI_CTRL0             0x00u
#define SPI_CTRL1             0x04u         /* word length and clock divider */
#define SPI_CTRL2             0x08u
#define SPI_STATUS            0x0Cu
#define SPI_INT_CTRL          0x10u
#define SPI_DATA              0x18u
#define SPI_CTRL3             0x1Cu
#define SPI_REVISION          0x60u
#define SPI_FEATURE           0x64u

/* SPI_CTRL0, with the names TI prints */
#define SPI_CTRL0_PHASE       1u            /* SCLKPH */
#define SPI_CTRL0_POLARITY    2u            /* SCLKPO */
#define SPI_CTRL0_MASTER      0xCu          /* OPM */
#define SPI_CTRL0_LSB         0x40u         /* LSB */
#define SPI_CTRL0_LOOPBACK    0x80u         /* LBM */
#define SPI_CTRL0_FORMAT      0x7000u       /* FFMT */
#define SPI_CTRL0_FS_LOW      0x8000u       /* SPIFSPO */
#define SPI_CTRL0_CLK_FB      0x10000u      /* SCLKFDBK */
#define SPI_CTRL0_FS_FB       0x20000u      /* FSFDBK */

/* SPI_CTRL2 */
#define SPI_CTRL2_ENABLE      1u            /* SSPEN */
#define SPI_CTRL2_TX_OUT      2u            /* TXDOE */
#define SPI_CTRL2_CLEAR_FIFO  0xCu
#define SPI_CTRL2_RESET       0x40u
#define SPI_CTRL2_RXTX        0x180u        /* RXEN, TXEN */
#define SPI_CTRL2_FS          0xC00u        /* FSOS */

/* SPI_STATUS */
#define SPI_STATUS_TX_READY   2u
#define SPI_STATUS_BUSY       4u
#define SPI_STATUS_RX_COUNT   0x3F0u

/* SPI_INT_CTRL */
#define SPI_INT_OVERRUN       1u            /* RFORIEN */
#define SPI_INT_UNDERRUN      2u            /* TFURIEN */
#define SPI_INT_RX            4u            /* RFTHIEN */
#define SPI_INT_TX            8u            /* TFTHIEN */
#define SPI_INT_RX_DMA        0x10u         /* RFDMAEN */
#define SPI_INT_TX_DMA        0x20u         /* TFDMAEN */
#define SPI_INT_RX_LEVEL      0xF80u        /* RFTHOD */
#define SPI_INT_TX_LEVEL      0x1F000u      /* TFTHOD */

struct SpiIntConfig {
    unsigned char fifo_irq;         /* interrupts when the FIFOs reach their levels */
    unsigned char dma;
    unsigned char error_irq;
    unsigned short tx_level;
    unsigned short rx_level;
};

struct SpiConfig {
    unsigned int clock;             /* +0x00: in Hz */
    unsigned char polarity;         /* +0x04 */
    unsigned char phase;            /* +0x05 */
    unsigned char bits;             /* +0x06: per word, 4 to 16 */
    unsigned char slave;            /* +0x07 */
    unsigned char loopback;         /* +0x08 */
    struct SpiIntConfig ints;       /* +0x0A */
    unsigned char lsb_first;        /* +0x12 */
    unsigned char fs_low;           /* +0x13 */
};

struct SpiPriv {
    unsigned int base;              /* +0x00 */
    unsigned char configured;       /* +0x04 */
    struct SpiConfig config;        /* +0x08 */
};

/* What the hardware can do. */
struct SpiInfo {
    unsigned short major;
    unsigned short minor;
    unsigned short release;
    unsigned short tx_fifo;
    unsigned short rx_fifo;
    unsigned short fifo_width;
};

extern struct SpiInfo g_spi_info;

/* driver */
void spi_set_config(struct SpiPriv *spi, const struct SpiConfig *config);
void spi_get_config(const struct SpiPriv *spi, struct SpiConfig *out);
void spi_get_default_config(struct SpiConfig *out);
void spi_apply_bits(struct SpiPriv *spi);
void spi_apply_bit_order(struct SpiPriv *spi);
void spi_apply_role(struct SpiPriv *spi);
void spi_apply_ints(struct SpiPriv *spi);
void spi_apply_fs_polarity(struct SpiPriv *spi);
void spi_read_info(unsigned int base);
unsigned char spi_read_phase(unsigned int base);
unsigned char spi_read_polarity(unsigned int base);
unsigned char spi_read_bits(unsigned int base);
unsigned char spi_read_slave(unsigned int base);
unsigned char spi_read_loopback(unsigned int base);
unsigned char spi_read_lsb_first(unsigned int base);
unsigned char spi_read_fs_low(unsigned int base);
void spi_read_ints(struct SpiIntConfig *out, unsigned int base);
void spi_power_on(unsigned int base);
void spi_power_off(unsigned int base);
void spi_apply_loopback(struct SpiPriv *spi);
void spi_hw_init(unsigned int base);
int spi_check_config(struct SpiConfig *config);
unsigned int spi_read_clock(unsigned int base);
void spi_read_config(unsigned int base, struct SpiConfig *out);
void spi_apply_clock(struct SpiPriv *spi);
void spi_apply_config(struct SpiPriv *spi);
void spi_clear_config(struct SpiPriv *spi);
void spi_transfer(struct Driver *drv, const unsigned short *tx, unsigned short *rx, int len);
void spi_print_config(const struct Driver *drv, unsigned int base);
void spi_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);

/* client */
struct Driver *spi_get_handle(unsigned char port);
int spi_ioctl(struct DrvReq *req, int port);
int spi_cmd_print_config(unsigned char port);
int spi_cmd_clear_config(unsigned char port);
int spi_cmd_get_default_config(struct SpiConfig *out, unsigned char port);
int spi_cmd_transfer(const unsigned short *tx, unsigned short *rx, int len, unsigned char port);
int spi_cmd_read_config(struct SpiConfig *out, unsigned char port);
int spi_cmd_get_config(struct SpiConfig *out, unsigned char port);
int spi_cmd_set_config(struct SpiConfig *config, unsigned char port);

#endif /* SPI_H */
