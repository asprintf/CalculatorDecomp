/* CFLAGS: -Os -fstack-protector */
/* I2C driver (21). */

#include "i2c.h"
#include "drv.h"
#include "gpio.h"
#include "pmu_client.h"
#include "timer.h"

#define I2C_PERIPH      26
#define I2C_WAIT_TICKS  1638
#define I2C_ERROR       (-50)

#define I2C_READ_BYTE() (*(volatile unsigned char *)&I2C_REGS->data)

int i2c_close(void)
{
    return 0;
}

void i2c_set_target(struct I2cPriv *i2c, unsigned short target)
{
    i2c->config->target = target;
    I2C_REGS->target = target;
}

int i2c_is_idle(void *unused)
{
    (void)unused;
    return !(I2C_REGS->status & I2C_STATUS_ACTIVE);
}

/* throw a received byte away. Returns 1 if there was none. */
int i2c_drain_rx(void *unused)
{
    (void)unused;
    if (I2C_REGS->status & I2C_STATUS_RX_READY) {
        (void)I2C_READ_BYTE();
        return 0;
    }
    return 1;
}

int i2c_is_tx_empty(void *unused)
{
    (void)unused;
    return I2C_REGS->status & I2C_STATUS_TX_EMPTY;
}

/* the touchpad has block commands 1 to 12. */
int i2c_block_cmd_valid(unsigned int cmd)
{
    return cmd >= 1 && cmd <= 12;
}

/* work out the clock timing: 1.8 us high, 1.3 us low. */
int i2c_open(struct I2cPriv *i2c)
{
    i2c->config->scl_high = clock_get_apb() / 1000000 * 18 / 10;
    i2c->config->scl_low = (clock_get_apb() / 1000000 * 13 + 5) / 10;
    pmu_cmd_set_800_mode(8, 1);
    return 0;
}

/* pull both lines low for 2 ms, then start the controller. */
int i2c_enable(struct I2cPriv *i2c)
{
    struct I2cConfig *config = i2c->config;

    pmu_cmd_set_800_mode(8, 0);
    gpio_set_direction(25, 0);
    gpio_set_direction(26, 0);
    gpio_set_output(25, 0);
    gpio_set_output(26, 0);
    delay_ms_thunk(2);
    pmu_cmd_periph_on(I2C_PERIPH);
    I2C_REGS->enable = 0;
    pmu_cmd_set_800_mode(8, 1);
    I2C_REGS->ctrl = config->ctrl;
    I2C_REGS->target = config->target;
    I2C_REGS->scl_high = config->scl_high;
    I2C_REGS->scl_low = config->scl_low;
    I2C_REGS->int_status = 0xFFFF;
    I2C_REGS->int_mask = config->int_mask;
    (void)I2C_REGS->int_clear[0].clear;
    (void)I2C_REGS->int_clear[1].clear;
    (void)I2C_REGS->int_clear[2].clear;
    (void)I2C_REGS->int_clear[3].clear;
    (void)I2C_REGS->int_clear[4].clear;
    (void)I2C_REGS->int_clear[5].clear;
    (void)I2C_REGS->int_clear[6].clear;
    (void)I2C_REGS->int_clear[7].clear;
    (void)I2C_REGS->int_clear[8].clear;
    (void)I2C_REGS->int_clear[9].clear;
    (void)I2C_REGS->int_clear[10].clear;
    I2C_REGS->enable = 1;
    return 0;
}

int i2c_disable(void)
{
    while (I2C_REGS->status & I2C_STATUS_ACTIVE)
        ;
    I2C_REGS->enable = 0;
    pmu_cmd_set_800_mode(8, 0);
    pmu_cmd_periph_off(I2C_PERIPH);
    return 0;
}

int i2c_wait_tx_empty(void)
{
    poll_until_timeout(i2c_is_tx_empty, 0, I2C_WAIT_TICKS);
    return i2c_is_tx_empty(0);
}

int i2c_wait_idle(void)
{
    poll_until_timeout(i2c_is_idle, 0, I2C_WAIT_TICKS);
    return i2c_is_idle(0);
}

int i2c_wait_rx_drained(void)
{
    poll_until_timeout(i2c_drain_rx, 0, I2C_WAIT_TICKS);
    return i2c_drain_rx(0);
}

/* read registers first to last of the device. */
int i2c_read_regs(unsigned char first, unsigned char last, unsigned char *dst)
{
    unsigned char len, left;
    int i;

    pmu_cmd_periph_on(I2C_PERIPH);
    if (!i2c_wait_idle() || !i2c_wait_rx_drained())
        return I2C_ERROR;
    len = last - first + 1;
    I2C_REGS->rx_level = len;
    I2C_REGS->tx_level = len + 1;
    I2C_REGS->data = first;
    left = len;
    while (left--)
        I2C_REGS->data = first++ | I2C_DATA_READ;
    if (!i2c_wait_tx_empty() || !i2c_wait_idle())
        return I2C_ERROR;
    for (i = 0; (I2C_REGS->status & I2C_STATUS_RX_READY) && len--; i++)
        dst[i] = I2C_READ_BYTE();
    if (!i2c_wait_rx_drained())
        return I2C_ERROR;
    return 0;
}

int i2c_write_regs(unsigned char first, unsigned char last, const unsigned char *src)
{
    unsigned char len;
    int i;

    pmu_cmd_periph_on(I2C_PERIPH);
    if (!i2c_wait_idle() || !i2c_wait_rx_drained())
        return I2C_ERROR;
    len = last - first + 1;
    I2C_REGS->rx_level = len;
    I2C_REGS->tx_level = len + 1;
    I2C_REGS->data = first;
    for (i = 0; i != len; i++)
        I2C_REGS->data = src[i];
    if (!i2c_wait_tx_empty() || !i2c_wait_idle() || !i2c_wait_rx_drained())
        return I2C_ERROR;
    return 0;
}

/* does not report errors. */
int i2c_write_byte(unsigned char val)
{
    pmu_cmd_periph_on(I2C_PERIPH);
    if (!i2c_wait_idle() || !i2c_wait_rx_drained())
        return 0;
    I2C_REGS->data = val;
    if (!i2c_wait_tx_empty() || !i2c_wait_idle())
        return 0;
    i2c_wait_rx_drained();
    return 0;
}

/* send a command and read its answer. */
int i2c_read_block(unsigned char cmd, unsigned char *dst, unsigned char len)
{
    unsigned char left;
    int i;

    pmu_cmd_periph_on(I2C_PERIPH);
    if (!i2c_wait_idle() || !i2c_wait_rx_drained())
        return I2C_ERROR;
    I2C_REGS->rx_level = len;
    I2C_REGS->tx_level = len + 1;
    I2C_REGS->data = cmd;
    if (!i2c_wait_tx_empty())
        return I2C_ERROR;
    left = len;
    while (left--)
        I2C_REGS->data = I2C_DATA_READ;
    if (!i2c_wait_idle())
        return I2C_ERROR;
    for (i = 0; (I2C_REGS->status & I2C_STATUS_RX_READY) && len--; i++)
        dst[i] = I2C_READ_BYTE();
    if (!i2c_wait_rx_drained())
        return I2C_ERROR;
    return 0;
}

/* send a command with its data (src may be 0). */
int i2c_write_block(unsigned char cmd, const unsigned char *src, unsigned char len)
{
    int i;

    pmu_cmd_periph_on(I2C_PERIPH);
    if (!i2c_wait_idle() || !i2c_wait_rx_drained())
        return I2C_ERROR;
    I2C_REGS->rx_level = len;
    I2C_REGS->tx_level = len + 1;
    I2C_REGS->data = cmd;
    if (src) {
        for (i = 0; len--; i++)
            I2C_REGS->data = src[i];
    }
    if (!i2c_wait_tx_empty() || !i2c_wait_idle() || !i2c_wait_rx_drained())
        return I2C_ERROR;
    return 0;
}

void i2c_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv = (struct Driver *)nu->info;
    struct I2cPriv *i2c = drv->priv;

    if (!i2c) {
        req->status = -15;
        return;
    }
    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
        drv->verbose = 1;
        req->status = i2c_open(i2c);
        break;
    case 7:
        req->status = i2c_close();
        break;
    case 100:
    case 101:
        break;
    case 1001:
        i2c_enable(i2c);
        break;
    case 1002:
        i2c_disable();
        break;
    case 1003:
        i2c_set_target(i2c, (unsigned char)req->arg0);
        break;
    case 1004:
        if (req->arg1)
            req->status = i2c_read_regs(req->arg0 >> 8, req->arg0, (unsigned char *)req->arg1);
        else
            req->status = -15;
        break;
    case 1005:
        if (!req->arg1)
            req->status = -15;
        else
            req->status = i2c_write_regs(req->arg0 >> 8, req->arg0, (const unsigned char *)req->arg1);
        break;
    case 1006:
        req->status = i2c_write_byte(req->arg0);
        break;
    case 1007:
        req->status = i2c_read_block(req->arg0 >> 16, (unsigned char *)req->arg1, req->arg0);
        break;
    case 1009:
        req->status = i2c_write_block(req->arg0, 0, 0);
        break;
    case 1008:
        req->status = i2c_write_block(req->arg0 >> 16, (const unsigned char *)req->arg1, req->arg0);
        break;
    default:
        req->status = -6;
        break;
    }
}
