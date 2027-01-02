/* CFLAGS: -Os */
/* Serial Flash Controller driver (16): FIFO transfers and commands. */

#include "serial_flash.h"
#include "drv.h"
#include "drv_table.h"
#include "nucleus/nucleus.h"
#include "timer.h"

/* What sfc_read_info reports. The meaning of feature bits 29-31 is not known. */
struct SfcInfo {
    unsigned int revision;
    unsigned int feature_b31;
    unsigned int feature_b30;
    unsigned int feature_b29;
    unsigned int clk_sync;        /* feature bit 25 */
    unsigned int dtr_supported;   /* feature bit 24 */
    unsigned int rx_fifo_size;
    unsigned int tx_fifo_size;
};

/* switch XIP mode (flash readable through the memory map) on or off. */
void sfc_set_xip(struct SerialFlashPriv *sfc, int en)
{
    if (en == sfc->xip)
        return;
    if (en)
        sfc->regs[SFC_CTRL] |= SFC_CTRL_XIP;
    else
        sfc->regs[SFC_CTRL] &= ~SFC_CTRL_XIP;
    while (sfc->regs[SFC_CTRL] & SFC_CTRL_ABORT)
        ;
    sfc->xip = en;
}

/* return 1 if the receive FIFO has data. */
int sfc_rx_ready(struct SerialFlashPriv *sfc)
{
    return (sfc->regs[SFC_STATUS] >> 1) & 1U;
}

/* return 1 if the transmit FIFO has room. */
int sfc_tx_ready(struct SerialFlashPriv *sfc)
{
    return sfc->regs[SFC_STATUS] & SFC_STATUS_TX_READY;
}

/* return 1 if the command has finished. */
int sfc_cmd_complete(struct SerialFlashPriv *sfc)
{
    return sfc->regs[SFC_INT_STATUS] & SFC_INT_STATUS_CMD_COMPLETE;
}

void sfc_read_info(struct SerialFlashPriv *sfc, struct SfcInfo *out)
{
    out->revision = sfc->regs[SFC_REVISION];
    out->feature_b31 = sfc->regs[SFC_FEATURE] >> 31;
    out->feature_b29 = (sfc->regs[SFC_FEATURE] >> 29) & 1u;
    out->dtr_supported = (sfc->regs[SFC_FEATURE] >> 24) & 1u;
    out->feature_b30 = (sfc->regs[SFC_FEATURE] >> 30) & 1u;
    out->clk_sync = (sfc->regs[SFC_FEATURE] >> 25) & 1u;
    out->rx_fifo_size = SFC_FEATURE_RX_FIFO_SIZE(sfc->regs[SFC_FEATURE]);
    out->tx_fifo_size = SFC_FEATURE_TX_FIFO_SIZE(sfc->regs[SFC_FEATURE]);
}

void sfc_abort(struct SerialFlashPriv *sfc)
{
    sfc->regs[SFC_CTRL] |= SFC_CTRL_ABORT;
    while (sfc->regs[SFC_CTRL] & SFC_CTRL_ABORT)
        ;
}

/* select SPI mode 0 or 3. */
void sfc_set_clk_mode(struct SerialFlashPriv *sfc)
{
    sfc->regs[SFC_CTRL] &= ~SFC_CTRL_CLK_MODE;
    sfc->regs[SFC_CTRL] |= (sfc->clk_mode & 1U) << 4;
}

/* set the clock divider to 2 * (clk_div + 1). */
void sfc_set_clk_div(struct SerialFlashPriv *sfc)
{
    sfc->regs[SFC_CTRL] &= ~SFC_CTRL_CLK_DIV;
    sfc->regs[SFC_CTRL] |= sfc->clk_div & SFC_CTRL_CLK_DIV;
}

/* leave XIP mode, abort any command and set the clock up again. */
int sfc_reset(struct SerialFlashPriv *sfc)
{
    sfc_set_xip(sfc, 0);
    sfc_abort(sfc);
    sfc_set_clk_mode(sfc);
    sfc_set_clk_div(sfc);
    return 0;
}

/* read a word, or the last 1-3 bytes, from the FIFO; returns how many bytes are still to come. */
unsigned int sfc_read_fifo(struct SerialFlashPriv *sfc, void *dst, unsigned int len)
{
    unsigned int i = 0;
    if (len <= 3u) {
        while (len != 0u) {
            ((unsigned char *)dst)[i++] = *(volatile unsigned char *)&sfc->regs[SFC_DATA];
            len--;
        }
    } else {
        *(unsigned int *)dst = sfc->regs[SFC_DATA];
        len -= 4u;
    }
    return len;
}

/* write a word, or the last 1-3 bytes, to the FIFO; returns how many bytes are still to come. */
unsigned int sfc_write_fifo(struct SerialFlashPriv *sfc, const void *src, unsigned int len)
{
    unsigned int i = 0;
    if (len <= 3u) {
        while (len != 0u) {
            unsigned char b = ((const unsigned char *)src)[i];
            len--;
            i++;
            *(volatile unsigned char *)&sfc->regs[SFC_DATA] = b;
        }
    } else {
        sfc->regs[SFC_DATA] = *(const unsigned int *)src;
        len -= 4u;
    }
    return len;
}

int sfc_write_cmd_regs(struct SerialFlashPriv *sfc, unsigned int cmd0, unsigned int cmd1, unsigned int cmd2,
                       unsigned int cmd3)
{
    sfc->regs[SFC_CMD0] = cmd0;
    sfc->regs[SFC_CMD1] = cmd1;
    sfc->regs[SFC_CMD2] = cmd2;
    sfc->regs[SFC_CMD3] = cmd3;
    return 0;
}

/* wait up to ms for the command to finish, then acknowledge it. */
int sfc_wait_cmd_complete(struct SerialFlashPriv *sfc, unsigned int ms)
{
    unsigned short timeout = (unsigned short)((ms << 15) / 1000u);

    if (poll_until_timeout(sfc_cmd_complete, sfc, timeout)) {
        sfc->regs[SFC_INT_STATUS] |= SFC_INT_STATUS_CMD_COMPLETE;
        sfc->regs[SFC_INT_CTRL] &= ~SFC_INT_CTRL_CMD_COMPLETE;
        return 0;
    }
    return -50;
}

/* start a flash command; if ms is not 0, also wait up to that long for it to finish. */
int sfc_start_cmd(struct SerialFlashPriv *sfc, struct SfcCmd cfg, unsigned int ms)
{
    unsigned int cmd1, cmd3;

    sfc_set_xip(sfc, 0);

    cmd1 = (((unsigned int)cfg.continuous & 1u) << 28) | (((unsigned int)cfg.opcode_len & 3u) << 24) |
           ((unsigned int)cfg.dummy_cycles << 16) | (cfg.addr_len & 7u);
    sfc->regs[SFC_INT_STATUS] |= SFC_INT_STATUS_CMD_COMPLETE;
    cmd3 = ((unsigned int)cfg.opcode << 24) | ((unsigned int)cfg.continue_code << 16) |
           (((unsigned int)cfg.chip_select & 3u) << 8) | (((unsigned int)cfg.io_mode << 5) & 0xFFu) |
           (((unsigned int)cfg.dtr & 1u) << 4) | (((unsigned int)cfg.status_mode & 1u) << 3) |
           (((unsigned int)cfg.read_status & 1u) << 2) | (((unsigned int)cfg.write & 1u) << 1);

    sfc->write_cmd_regs(sfc, cfg.addr, cmd1, cfg.data_len, cmd3);
    sfc->regs[SFC_INT_CTRL] |= SFC_INT_CTRL_CMD_COMPLETE;
    if (ms)
        return sfc_wait_cmd_complete(sfc, ms);
    return 0;
}

/* run a status command and return the flash status byte, or a negative error. */
int sfc_read_flash_status(struct SerialFlashPriv *sfc, struct SfcCmd cfg, unsigned int ms)
{
    int rc = sfc_start_cmd(sfc, cfg, ms);

    if (rc == 0)
        return (int)(sfc->regs[SFC_FLASH_STATUS] & 0xFFu);
    return rc;
}

int sfc_wait_rx_ready(struct SerialFlashPriv *sfc)
{
    return poll_until_timeout(sfc_rx_ready, sfc, 0xA3u) ? 0 : -50;
}

/* run a read command and fetch count bytes; returns the number read. */
int sfc_read_data(struct SerialFlashPriv *sfc, struct SfcCmd cfg, unsigned int *buf, unsigned int count, unsigned int ms)
{
    unsigned int rem = count;
    int rc = -50;
    unsigned int chunk;
    unsigned int n;
#ifdef BOOTLOADER
    unsigned int saved = TCT_Control_Interrupts((unsigned int)-1);
#endif

    sfc_start_cmd(sfc, cfg, 0u);
    while ((int)rem > 0) {
        rc = sfc_wait_rx_ready(sfc);
        if (rc != 0)
            goto done;
        if (rem >= SFC_FEATURE_RX_FIFO_SIZE(sfc->regs[SFC_FEATURE]))
            chunk = SFC_FEATURE_RX_FIFO_SIZE(sfc->regs[SFC_FEATURE]);
        else
            chunk = rem;
        n = chunk;
        while (n != 0u) {
            n = sfc->read_fifo(sfc, buf, n);
            buf++;
            continue;   /* does nothing, but the compiled code depends on it */
        }
        rem -= chunk;
    }
    if (rc == 0 && sfc_wait_cmd_complete(sfc, ms) != 0)
        rem = count;
done:
#ifdef BOOTLOADER
    TCT_Control_Interrupts(saved);
#endif
    return (int)(count - rem);
}

int sfc_wait_tx_ready(struct SerialFlashPriv *sfc)
{
    return poll_until_timeout(sfc_tx_ready, sfc, 0xA3u) ? 0 : -50;
}

/* run a write command and send count bytes; returns the number written. Like the read side, it uses the
   size of the receive FIFO. */
int sfc_write_data(struct SerialFlashPriv *sfc, struct SfcCmd cfg, unsigned int *buf, unsigned int count, unsigned int ms)
{
    unsigned int rem = count;
    int rc = -50;
    unsigned int chunk;
    unsigned int n;
#ifdef BOOTLOADER
    unsigned int saved = TCT_Control_Interrupts((unsigned int)-1);
#endif

    sfc_start_cmd(sfc, cfg, 0u);
    while ((int)rem > 0) {
        rc = sfc_wait_tx_ready(sfc);
        if (rc != 0)
            goto done;
        if (rem >= SFC_FEATURE_RX_FIFO_SIZE(sfc->regs[SFC_FEATURE]))
            chunk = SFC_FEATURE_RX_FIFO_SIZE(sfc->regs[SFC_FEATURE]);
        else
            chunk = rem;
        n = chunk;
        while (n != 0u) {
            n = sfc->write_fifo(sfc, buf, n);
            buf++;
            continue;   /* does nothing, but the compiled code depends on it */
        }
        rem -= chunk;
    }
    if (rc == 0 && sfc_wait_cmd_complete(sfc, ms) != 0)
        rem = count;
done:
#ifdef BOOTLOADER
    TCT_Control_Interrupts(saved);
#endif
    return (int)(count - rem);
}

/* commands of the serial flash controller. */
void sfc_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    int cmd = (int)req->cmd;

    req->status = 0;
    drv = (struct Driver *)nu->info;
    switch (cmd) {
    case 1:
        sfc_reset(drv->priv);
        break;
    case 7:
        return;
    case 1000:
        sfc_read_info(drv->priv, (struct SfcInfo *)req->arg1);
        break;
    case 1001: {
        const struct SfcCmd *flash_cmd = (const struct SfcCmd *)req->arg1;

        req->status = sfc_start_cmd(drv->priv, *flash_cmd, req->timeout);
        break;
    }
    case 1002: {
        const struct SfcCmd *flash_cmd = (const struct SfcCmd *)req->arg1;
        unsigned int n = sfc_read_data(drv->priv, *flash_cmd, (unsigned int *)req->buf, req->len, req->timeout);

        req->done = n;
        if (n != req->len)
            req->status = -50;
        break;
    }
    case 1003: {
        const struct SfcCmd *flash_cmd = (const struct SfcCmd *)req->arg1;

        req->status = sfc_read_flash_status(drv->priv, *flash_cmd, req->timeout);
        if (req->status >= 0) {
            req->arg0 = req->status;
            req->status = 0;
        } else {
            req->arg0 = 0u;
        }
        break;
    }
    case 1004: {
        const struct SfcCmd *flash_cmd = (const struct SfcCmd *)req->arg1;
        unsigned int n = sfc_write_data(drv->priv, *flash_cmd, (unsigned int *)req->buf, req->len, req->timeout);

        req->done = n;
        if (n != req->len)
            req->status = -50;
        break;
    }
    case 1005:
        sfc_set_xip(drv->priv, 1);
        break;
    case 1006:
        sfc_set_xip(drv->priv, 0);
        break;
    default:
        req->status = -6;
        break;
    }
}
