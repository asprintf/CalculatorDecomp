/* CFLAGS: -Os -fstack-protector */
/* SPI driver (10) for the Faraday FTSSP010 in the CX II. */

#include "spi.h"
#include "console.h"
#include "drv.h"
#include "libc.h"
#include "pmu_client.h"

#define SPI_LCD_BASE  0x90040000u

/* remember the configuration for the next transfers. */
void spi_set_config(struct SpiPriv *spi, const struct SpiConfig *config)
{
    spi->config.clock = config->clock;
    spi->config.polarity = config->polarity;
    spi->config.phase = config->phase;
    spi->config.bits = config->bits;
    spi->config.slave = config->slave;
    spi->config.ints.fifo_irq = config->ints.fifo_irq;
    spi->config.ints.dma = config->ints.dma;
    spi->config.ints.error_irq = config->ints.error_irq;
    spi->config.ints.tx_level = config->ints.tx_level;
    spi->config.ints.rx_level = config->ints.rx_level;
    spi->config.lsb_first = config->lsb_first;
    spi->config.fs_low = config->fs_low;
    spi->configured = 1;
}

void spi_get_config(const struct SpiPriv *spi, struct SpiConfig *out)
{
    out->clock = spi->config.clock;
    out->polarity = spi->config.polarity;
    out->phase = spi->config.phase;
    out->bits = spi->config.bits;
    out->slave = spi->config.slave;
    out->loopback = spi->config.loopback;
    out->ints.fifo_irq = spi->config.ints.fifo_irq;
    out->ints.dma = spi->config.ints.dma;
    out->ints.error_irq = spi->config.ints.error_irq;
    out->ints.tx_level = spi->config.ints.tx_level;
    out->ints.rx_level = spi->config.ints.rx_level;
    out->lsb_first = spi->config.lsb_first;
    out->fs_low = spi->config.fs_low;
}

/* mode 3, 8 bits, 1 MHz. */
void spi_get_default_config(struct SpiConfig *out)
{
    out->clock = 1000000;
    out->polarity = 1;
    out->phase = 1;
    out->bits = 8;
    out->slave = 0;
    out->ints.fifo_irq = 0;
    out->ints.dma = 0;
    out->ints.error_irq = 0;
    out->ints.tx_level = 0;
    out->ints.rx_level = 0;
    out->lsb_first = 0;
    out->fs_low = 0;
}

void spi_apply_bits(struct SpiPriv *spi)
{
    SPI_REG(spi->base, SPI_CTRL1) &= ~0x7F0000u;
    SPI_REG(spi->base, SPI_CTRL1) |= ((spi->config.bits - 1) & 0x7F) << 16;
}

void spi_apply_bit_order(struct SpiPriv *spi)
{
    SPI_REG(spi->base, SPI_CTRL0) &= ~SPI_CTRL0_LSB;
    SPI_REG(spi->base, SPI_CTRL0) |= spi->config.lsb_first << 6;
}

/* master or slave. */
void spi_apply_role(struct SpiPriv *spi)
{
    if (spi->config.slave == 0) {
        SPI_REG(spi->base, SPI_CTRL0) |= SPI_CTRL0_FS_FB;
        SPI_REG(spi->base, SPI_CTRL0) |= SPI_CTRL0_CLK_FB;
        SPI_REG(spi->base, SPI_CTRL0) &= ~SPI_CTRL0_MASTER;
        SPI_REG(spi->base, SPI_CTRL0) |= SPI_CTRL0_MASTER;
    } else {
        SPI_REG(spi->base, SPI_CTRL0) &= ~SPI_CTRL0_FS_FB;
        SPI_REG(spi->base, SPI_CTRL0) &= ~SPI_CTRL0_CLK_FB;
        SPI_REG(spi->base, SPI_CTRL0) &= ~SPI_CTRL0_MASTER;
        SPI_REG(spi->base, SPI_CTRL0) |= 0;
    }
}

void spi_apply_ints(struct SpiPriv *spi)
{
    SPI_REG(spi->base, SPI_INT_CTRL) &= ~0x20000u;
    if (spi->config.ints.dma == 1) {
        SPI_REG(spi->base, SPI_INT_CTRL) |= SPI_INT_TX_DMA;
        SPI_REG(spi->base, SPI_INT_CTRL) |= spi->config.ints.dma << 4;
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_TX_LEVEL;
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_RX_LEVEL;
        SPI_REG(spi->base, SPI_INT_CTRL) |= (spi->config.ints.tx_level & 0x1F) << 12;
        SPI_REG(spi->base, SPI_INT_CTRL) |= (spi->config.ints.rx_level & 0x1F) << 7;
    } else {
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_TX_DMA;
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_RX_DMA;
    }
    if (spi->config.ints.fifo_irq == 1) {
        SPI_REG(spi->base, SPI_INT_CTRL) |= SPI_INT_TX;
        SPI_REG(spi->base, SPI_INT_CTRL) |= spi->config.ints.fifo_irq << 2;
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_TX_LEVEL;
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_RX_LEVEL;
        SPI_REG(spi->base, SPI_INT_CTRL) |= (spi->config.ints.tx_level & 0x1F) << 12;
        SPI_REG(spi->base, SPI_INT_CTRL) |= (spi->config.ints.rx_level & 0x1F) << 7;
    } else {
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_TX;
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_RX;
    }
    if (spi->config.ints.error_irq == 1) {
        SPI_REG(spi->base, SPI_INT_CTRL) |= SPI_INT_UNDERRUN;
        SPI_REG(spi->base, SPI_INT_CTRL) |= spi->config.ints.error_irq;
    } else {
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_UNDERRUN;
        SPI_REG(spi->base, SPI_INT_CTRL) &= ~SPI_INT_OVERRUN;
    }
}

void spi_apply_fs_polarity(struct SpiPriv *spi)
{
    SPI_REG(spi->base, SPI_CTRL0) &= ~SPI_CTRL0_FS_LOW;
    SPI_REG(spi->base, SPI_CTRL0) |= spi->config.fs_low << 15;
}

void spi_read_info(unsigned int base)
{
    unsigned int revision = SPI_REG(base, SPI_REVISION);
    unsigned int feature = SPI_REG(base, SPI_FEATURE);

    g_spi_info.major = (revision >> 16) & 0xFF;
    g_spi_info.minor = (revision >> 8) & 0xFF;
    g_spi_info.release = revision & 0xFF;
    g_spi_info.tx_fifo = ((feature >> 16) & 0xFF) + 1;
    g_spi_info.rx_fifo = ((feature >> 8) & 0xFF) + 1;
    g_spi_info.fifo_width = (feature & 0xFF) + 1;
}

unsigned char spi_read_phase(unsigned int base)
{
    return SPI_REG(base, SPI_CTRL0) & SPI_CTRL0_PHASE;
}

unsigned char spi_read_polarity(unsigned int base)
{
    return (SPI_REG(base, SPI_CTRL0) & SPI_CTRL0_POLARITY) / SPI_CTRL0_POLARITY;
}

unsigned char spi_read_bits(unsigned int base)
{
    return ((SPI_REG(base, SPI_CTRL1) & 0x7F0000) >> 16) + 1;
}

unsigned char spi_read_slave(unsigned int base)
{
    return (SPI_REG(base, SPI_CTRL0) & SPI_CTRL0_MASTER) != SPI_CTRL0_MASTER;
}

unsigned char spi_read_loopback(unsigned int base)
{
    return (SPI_REG(base, SPI_CTRL0) & SPI_CTRL0_LOOPBACK) / SPI_CTRL0_LOOPBACK;
}

unsigned char spi_read_lsb_first(unsigned int base)
{
    return (SPI_REG(base, SPI_CTRL0) & SPI_CTRL0_LSB) / SPI_CTRL0_LSB;
}

unsigned char spi_read_fs_low(unsigned int base)
{
    return (SPI_REG(base, SPI_CTRL0) & SPI_CTRL0_FS_LOW) / SPI_CTRL0_FS_LOW;
}

void spi_read_ints(struct SpiIntConfig *out, unsigned int base)
{
    out->fifo_irq = (SPI_REG(base, SPI_INT_CTRL) & SPI_INT_TX) >> 3;
    out->dma = (SPI_REG(base, SPI_INT_CTRL) & SPI_INT_TX_DMA) >> 5;
    out->error_irq = (SPI_REG(base, SPI_INT_CTRL) & SPI_INT_UNDERRUN) >> 1;
    out->tx_level = (SPI_REG(base, SPI_INT_CTRL) & SPI_INT_TX_LEVEL) >> 12;
    out->rx_level = (SPI_REG(base, SPI_INT_CTRL) & SPI_INT_RX_LEVEL) >> 7;
}

/* switch the clock of the port and its outputs on. */
void spi_power_on(unsigned int base)
{
    pmu_cmd_periph_on(base == SPI_LCD_BASE ? 0 : 8);
    SPI_REG(base, SPI_CTRL2) |= SPI_CTRL2_RXTX;
    SPI_REG(base, SPI_CTRL2) |= SPI_CTRL2_TX_OUT;
}

void spi_power_off(unsigned int base)
{
    SPI_REG(base, SPI_CTRL2) &= ~SPI_CTRL2_ENABLE;
    SPI_REG(base, SPI_CTRL2) |= SPI_CTRL2_RESET;
    SPI_REG(base, SPI_CTRL2) &= ~SPI_CTRL2_RXTX;
    SPI_REG(base, SPI_CTRL2) &= ~SPI_CTRL2_TX_OUT;
    pmu_cmd_periph_off(base == SPI_LCD_BASE ? 0 : 8);
}

/* loopback works only as a master. */
void spi_apply_loopback(struct SpiPriv *spi)
{
    spi_power_on(spi->base);
    if (spi->config.loopback == 1) {
        spi->config.slave = 0;
        spi_apply_role(spi);
    }
    SPI_REG(spi->base, SPI_CTRL0) &= ~SPI_CTRL0_LOOPBACK;
    SPI_REG(spi->base, SPI_CTRL0) |= spi->config.loopback << 7;
    spi_power_off(spi->base);
}

void spi_hw_init(unsigned int base)
{
    struct SpiPriv spi;

    spi_power_on(base);
    spi_read_info(base);
    spi.base = base;
    SPI_REG(base, SPI_CTRL2) &= ~SPI_CTRL2_ENABLE;
    SPI_REG(base, SPI_CTRL2) |= SPI_CTRL2_RESET;
    SPI_REG(base, SPI_CTRL0) &= ~SPI_CTRL0_FORMAT;
    SPI_REG(base, SPI_CTRL0) |= 0x1000;          /* SPI format */
    spi.config.slave = 0;
    spi_apply_role(&spi);
    spi.config.lsb_first = 0;
    spi_apply_bit_order(&spi);
    spi.config.loopback = 0;
    spi_apply_loopback(&spi);
    spi.config.fs_low = 0;
    spi_apply_fs_polarity(&spi);
    SPI_REG(base, SPI_CTRL2) &= ~SPI_CTRL2_FS;
    SPI_REG(base, SPI_CTRL2) &= ~SPI_CTRL2_RXTX;
    SPI_REG(base, SPI_CTRL2) |= SPI_CTRL2_CLEAR_FIFO;
    SPI_REG(base, SPI_CTRL2) &= ~SPI_CTRL2_TX_OUT;
    spi.config.ints.fifo_irq = 0;
    spi.config.ints.dma = 0;
    spi.config.ints.error_irq = 0;
    spi.config.ints.tx_level = 0;
    spi.config.ints.rx_level = 0;
    spi_apply_ints(&spi);
    SPI_REG(base, SPI_CTRL3) &= ~0x3FFu;
    SPI_REG(base, SPI_CTRL3) |= 0;
    spi_power_off(base);
}

/* return -101 if the configuration is not possible. A clock that is out of range becomes 1 MHz. */
int spi_check_config(struct SpiConfig *config)
{
    if (config->bits < 4 || config->bits > 16)
        return -101;
    if (config->clock < clock_get_apb() / 131072 + 1 || config->clock > clock_get_apb() / 2)
        config->clock = 1000000;
    if (config->ints.tx_level > g_spi_info.tx_fifo || config->ints.rx_level > g_spi_info.rx_fifo)
        return -101;
    return 0;
}

unsigned int spi_read_clock(unsigned int base)
{
    return clock_get_apb() / (((SPI_REG(base, SPI_CTRL1) & 0xFFFF) + 1) * 2);
}

void spi_read_config(unsigned int base, struct SpiConfig *out)
{
    spi_power_on(base);
    out->clock = spi_read_clock(base);
    out->polarity = spi_read_polarity(base);
    out->phase = spi_read_phase(base);
    out->bits = spi_read_bits(base);
    out->slave = spi_read_slave(base);
    out->loopback = spi_read_loopback(base);
    spi_read_ints(&out->ints, base);
    out->lsb_first = spi_read_lsb_first(base);
    out->fs_low = spi_read_fs_low(base);
    spi_power_off(base);
}

void spi_apply_clock(struct SpiPriv *spi)
{
    unsigned char mode = (spi->config.polarity << 1) | spi->config.phase;
    unsigned short divider = clock_get_apb() / (spi->config.clock * 2) - 1;

    SPI_REG(spi->base, SPI_CTRL0) &= ~3u;
    SPI_REG(spi->base, SPI_CTRL0) |= mode;
    SPI_REG(spi->base, SPI_CTRL1) &= ~0xFFFFu;
    SPI_REG(spi->base, SPI_CTRL1) |= divider;
}

void spi_apply_config(struct SpiPriv *spi)
{
    spi_power_on(spi->base);
    spi_apply_bits(spi);
    spi_apply_clock(spi);
    spi_apply_role(spi);
    spi_apply_bit_order(spi);
    spi_apply_loopback(spi);
    spi_apply_ints(spi);
    spi_apply_fs_polarity(spi);
    spi_power_off(spi->base);
}

void spi_clear_config(struct SpiPriv *spi)
{
    spi->configured = 0;
    memset(&spi->config, 0, sizeof(spi->config));
}

void spi_transfer(struct Driver *drv, const unsigned short *tx, unsigned short *rx, int len)
{
    struct SpiPriv *spi = drv->priv;
    unsigned int first = len < g_spi_info.tx_fifo ? len : g_spi_info.tx_fifo;
    unsigned int saved = TCT_Control_Interrupts((unsigned int)-1);
    unsigned short sent, received, mask;
    unsigned int saved2;

    spi_apply_config(spi);
    spi_power_on(spi->base);
    mask = ~(0xFFFFFFFFu << spi->config.bits);
    for (sent = 0; sent < first; sent++)
        SPI_REG(spi->base, SPI_DATA) = tx[sent];
    SPI_REG(spi->base, SPI_CTRL2) |= SPI_CTRL2_ENABLE;
    received = 0;
    while (sent < len) {
        if (SPI_REG(spi->base, SPI_STATUS) & SPI_STATUS_TX_READY)
            SPI_REG(spi->base, SPI_DATA) = tx[sent++];
        if (SPI_REG(spi->base, SPI_STATUS) & SPI_STATUS_RX_COUNT)
            rx[received++] = SPI_REG(spi->base, SPI_DATA) & mask;
    }
    while (received < len) {
        if (SPI_REG(spi->base, SPI_STATUS) & SPI_STATUS_RX_COUNT)
            rx[received++] = SPI_REG(spi->base, SPI_DATA) & mask;
    }
    while (SPI_REG(spi->base, SPI_STATUS) & SPI_STATUS_BUSY)
        ;
    spi_power_off(spi->base);
    TCT_Control_Interrupts(saved);
}

void spi_print_config(const struct Driver *drv, unsigned int base)
{
    unsigned int ctrl0, ctrl1, ctrl2, ctrl3, int_ctrl;

    spi_power_on(base);
    ctrl0 = SPI_REG(base, SPI_CTRL0);
    ctrl1 = SPI_REG(base, SPI_CTRL1);
    ctrl2 = SPI_REG(base, SPI_CTRL2);
    ctrl3 = SPI_REG(base, SPI_CTRL3);
    int_ctrl = SPI_REG(base, SPI_INT_CTRL);
    spi_power_off(base);
    console_puts_if_enabled(drv, "\r\n\r\n");
    console_puts_if_enabled(drv, "Configuration for SPI: ");
    log_u32_hex(drv, base);
    console_puts_if_enabled(drv, "\r\n-------------------------------\r\n");
    console_puts_if_enabled(drv, "Revision (Major.Minor.Release): ");
    log_u32_dec(drv, g_spi_info.major);
    console_puts_if_enabled(drv, ".");
    log_u32_dec(drv, g_spi_info.minor);
    console_puts_if_enabled(drv, ".");
    log_u32_dec(drv, g_spi_info.release);
    console_puts_if_enabled(drv, "\r\nTX FIFO Depth: ");
    log_u32_dec(drv, g_spi_info.tx_fifo);
    console_puts_if_enabled(drv, "\r\nRX FIFO Depth: ");
    log_u32_dec(drv, g_spi_info.rx_fifo);
    console_puts_if_enabled(drv, "\r\nFIFO Width: ");
    log_u32_dec(drv, g_spi_info.fifo_width);
    console_puts_if_enabled(drv, "\r\nControl Register 0: ");
    log_u32_hex(drv, ctrl0);
    console_puts_if_enabled(drv, "\r\n    FSFDBK: ");
    log_u32_dec(drv, (ctrl0 & SPI_CTRL0_FS_FB) >> 17);
    console_puts_if_enabled(drv, "\r\n    SCLKFDBK: ");
    log_u32_dec(drv, (ctrl0 & SPI_CTRL0_CLK_FB) >> 16);
    console_puts_if_enabled(drv, "\r\n    SPIFSPO: ");
    log_u32_dec(drv, (ctrl0 & SPI_CTRL0_FS_LOW) >> 15);
    console_puts_if_enabled(drv, "\r\n    FFMT: ");
    log_u32_dec(drv, (ctrl0 & SPI_CTRL0_FORMAT) >> 12);
    console_puts_if_enabled(drv, "\r\n    LBM: ");
    log_u32_dec(drv, (ctrl0 & SPI_CTRL0_LOOPBACK) >> 7);
    console_puts_if_enabled(drv, "\r\n    LSB: ");
    log_u32_dec(drv, (ctrl0 & SPI_CTRL0_LSB) >> 6);
    console_puts_if_enabled(drv, "\r\n    OPM: ");
    log_u32_dec(drv, (ctrl0 & SPI_CTRL0_MASTER) >> 2);
    console_puts_if_enabled(drv, "\r\n    SCLKPO: ");
    log_u32_dec(drv, (ctrl0 & SPI_CTRL0_POLARITY) >> 1);
    console_puts_if_enabled(drv, "\r\n    SCLKPH: ");
    log_u32_dec(drv, ctrl0 & SPI_CTRL0_PHASE);
    console_puts_if_enabled(drv, "\r\nControl Register 1: ");
    log_u32_hex(drv, ctrl1);
    console_puts_if_enabled(drv, "\r\n    SDL: ");
    log_u32_dec(drv, (ctrl1 & 0x7F0000) >> 16);
    console_puts_if_enabled(drv, "\r\n    SCLKDIV: ");
    log_u32_dec(drv, ctrl1 & 0xFFFF);
    console_puts_if_enabled(drv, "\r\nControl Register 2: ");
    log_u32_hex(drv, ctrl2);
    console_puts_if_enabled(drv, "\r\n   FSOS: ");
    log_u32_dec(drv, (ctrl2 & SPI_CTRL2_FS) >> 10);
    console_puts_if_enabled(drv, "\r\n   FS: ");
    log_u32_dec(drv, (ctrl2 & 0x200) >> 9);
    console_puts_if_enabled(drv, "\r\n   TXEN: ");
    log_u32_dec(drv, (ctrl2 & 0x100) >> 8);
    console_puts_if_enabled(drv, "\r\n   RXEN: ");
    log_u32_dec(drv, (ctrl2 & 0x80) >> 7);
    console_puts_if_enabled(drv, "\r\n   TXDOE: ");
    log_u32_dec(drv, (ctrl2 & SPI_CTRL2_TX_OUT) >> 1);
    console_puts_if_enabled(drv, "\r\n   SSPEN: ");
    log_u32_dec(drv, ctrl2 & SPI_CTRL2_ENABLE);
    console_puts_if_enabled(drv, "\r\nControl Register 3: ");
    log_u32_hex(drv, ctrl3);
    console_puts_if_enabled(drv, "\r\n   PCL: ");
    log_u32_dec(drv, ctrl3 & 0x3FF);
    console_puts_if_enabled(drv, "\r\nInterrupt Control Register: ");
    log_u32_hex(drv, int_ctrl);
    console_puts_if_enabled(drv, "\r\n   TFTHOD: ");
    log_u32_dec(drv, (int_ctrl & SPI_INT_TX_LEVEL) >> 12);
    console_puts_if_enabled(drv, "\r\n   RFTHOD: ");
    log_u32_dec(drv, (int_ctrl & SPI_INT_RX_LEVEL) >> 7);
    console_puts_if_enabled(drv, "\r\n   TFDMAEN: ");
    log_u32_dec(drv, (int_ctrl & SPI_INT_TX_DMA) >> 5);
    console_puts_if_enabled(drv, "\r\n   RFDMAEN: ");
    log_u32_dec(drv, (int_ctrl & SPI_INT_RX_DMA) >> 4);
    console_puts_if_enabled(drv, "\r\n   TFTHIEN: ");
    log_u32_dec(drv, (int_ctrl & SPI_INT_TX) >> 3);
    console_puts_if_enabled(drv, "\r\n   RFTHIEN: ");
    log_u32_dec(drv, (int_ctrl & SPI_INT_RX) >> 2);
    console_puts_if_enabled(drv, "\r\n   TFURIEN: ");
    log_u32_dec(drv, (int_ctrl & SPI_INT_UNDERRUN) >> 1);
    console_puts_if_enabled(drv, "\r\n   RFORIEN: ");
    log_u32_dec(drv, int_ctrl & SPI_INT_OVERRUN);
    console_puts_if_enabled(drv, "\r\n\r\n");
}

void spi_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    struct SpiPriv *spi;
    struct SpiConfig *config;

    req->status = -15;
    drv = (struct Driver *)nu->info;
    spi = drv->priv;
    if (!spi)
        return;
    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
        spi_hw_init(spi->base);
        break;
    case 7:
        spi_power_off(spi->base);
        break;
    case 100:
    case 101:
        break;
    case 1008:
        if (req->buf)
            spi_get_default_config(req->buf);
        else
            req->status = -15;
        break;
    case 1001:
        config = req->buf;
        if (config) {
            req->status = spi_check_config(config);
            if (req->status == 0)
                spi_set_config(spi, config);
        } else {
            req->status = -15;
        }
        break;
    case 1002:
        config = req->buf;
        if (!config)
            req->status = -15;
        else if (!spi->configured)
            req->status = -100;
        else
            spi_get_config(spi, config);
        break;
    case 1007:
        spi_clear_config(spi);
        break;
    case 1006:
        config = req->buf;
        if (config)
            spi_read_config(spi->base, config);
        else
            req->status = -15;
        break;
    case 1005:
        if (!req->arg1 || !req->buf)
            req->status = -15;
        else if (!spi->configured)
            req->status = -100;
        else
            spi_transfer(drv, req->buf, (unsigned short *)req->arg1, req->len);
        break;
    case 1009:
        spi_print_config(drv, spi->base);
        break;
    default:
        req->status = -6;
        break;
    }
}
