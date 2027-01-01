/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* gpio driver (18): save, restore, interrupt setup, commands and client wrappers. */

#include "gpio.h"
#include "drv.h"
#include "isrmgr.h"

/* Registers of one GPIO bank: one bit for each of its 8 pins. */
#define GPIO_INT_PENDING     0x00u    /* status after masking */
#define GPIO_INT_STATUS      0x04u    /* write 1 to acknowledge */
#define GPIO_INT_ENABLE      0x08u    /* write 1 to enable; reads back the mask */
#define GPIO_INT_DISABLE     0x0Cu    /* write 1 to disable */
#define GPIO_DIRECTION       0x10u    /* 1 = input */
#define GPIO_OUTPUT          0x14u
#define GPIO_INPUT           0x18u
#define GPIO_INVERT          0x1Cu
#define GPIO_STICKY          0x20u
#define GPIO_REG_24          0x24u

/* Banks 0-3 are 0x40 bytes apart; bank 4 is at 0x140. */
#define GPIO_BANK_OFF(pin) \
    ((pin) <= 7 ? 0x00u : (pin) <= 15 ? 0x40u : (pin) <= 23 ? 0x80u : (pin) <= 31 ? 0xC0u : 0x140u)
#define GPIO_BANK_OFF_U(pin) \
    ((pin) <= 7u ? 0x00u : (pin) <= 15u ? 0x40u : (pin) <= 23u ? 0x80u : (pin) <= 31u ? 0xC0u : 0x140u)
#define GPIO_REG8(base, off, pin) \
    (*(volatile unsigned char *)((unsigned int)(base) + (off) + GPIO_BANK_OFF(pin)))
#define GPIO_REG8_U(base, off, pin) \
    (*(volatile unsigned char *)((unsigned int)(base) + (off) + GPIO_BANK_OFF_U(pin)))

extern unsigned int g_gpio_state[];

/* return 1 if this is a GPIO number the driver knows (0..32). */
int gpio_is_valid(unsigned int slot)
{
    return slot <= 32U;
}

/* save the interrupt masks of the five banks. */
void gpio_save_int_masks(const unsigned char *base)
{
    unsigned short pin;

    for (pin = 0u; pin < 40u; pin = (unsigned short)(pin + 8u))
        g_gpio_state[pin >> 3] = GPIO_REG8(base, GPIO_INT_ENABLE, pin);
}

/* put back the interrupt masks of the five banks. */
unsigned char *gpio_restore_int_masks(unsigned char *dst)
{
    unsigned short pin;

    for (pin = 0u; pin < 40u; pin = (unsigned short)(pin + 8u)) {
        unsigned int off;
        if (pin <= 7u)
            off = 0u;
        else if (pin <= 15u)
            off = 64u;
        else if (pin <= 23u)
            off = 128u;
        else if (pin <= 31u)
            off = 192u;
        else
            off = 320u;
        *(volatile unsigned char *)((unsigned int)dst + GPIO_INT_ENABLE + off) = (unsigned char)g_gpio_state[pin >> 3];
    }
    return dst;
}

/* copy the registers of the five banks, except the write-only GPIO_INT_DISABLE. */
void gpio_snapshot_regs(const unsigned char *src, unsigned char *dst)
{
    unsigned int i;

    for (i = 0; i < 5; i++) {
        int pin = (int)(i * 8u);
        unsigned char *row = dst + i * 10;
        row[0] = GPIO_REG8(src, GPIO_INT_PENDING, pin);
        row[1] = GPIO_REG8(src, GPIO_INT_STATUS, pin);
        row[2] = GPIO_REG8(src, GPIO_INT_ENABLE, pin);
        row[4] = GPIO_REG8(src, GPIO_DIRECTION, pin);
        row[5] = GPIO_REG8(src, GPIO_OUTPUT, pin);
        row[6] = GPIO_REG8(src, GPIO_INPUT, pin);
        row[7] = GPIO_REG8(src, GPIO_INVERT, pin);
        row[8] = GPIO_REG8(src, GPIO_STICKY, pin);
        row[9] = GPIO_REG8(src, GPIO_REG_24, pin);
    }
}

/* disable and acknowledge every GPIO interrupt, then start the interrupt manager. */
int gpio_init_hw(unsigned int *obj)
{
    void (*cb)(void) = (void (*)(void))obj[2];
    unsigned char *base = (unsigned char *)obj[1];
    short pin;

    if (cb)
        cb();
    for (pin = 0; pin < 40; pin = (short)(pin + 8)) {
        GPIO_REG8(base, GPIO_INT_DISABLE, pin) = 0xFFu;
        GPIO_REG8(base, GPIO_INT_STATUS, pin) = 0xFFu;
    }
    return isrmgr_init();
}

int gpio_deinit_hw(void) { return isrmgr_deinit(); }

/* GPIO driver ioctl dispatcher (cmds 1, 7, 100, 101, 1001..1014). */
void gpio_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    int cmd;
    unsigned int wrap;
    unsigned int *ctx;
    unsigned int raw_pin;
    unsigned int pin;
    unsigned int base;

    req[2] = (unsigned int)-15;
    wrap = drv[7];
    ctx = *(unsigned int **)(wrap + 76);
    raw_pin = req[3];
    if (ctx == 0)
        return;
    cmd = (int)req[0];
    raw_pin &= 0xFFu;
    pin = *(const unsigned char *)(ctx[0] + raw_pin);
    base = ctx[1];
    req[2] = 0u;

    switch (cmd) {
    case 1u:
        *(unsigned int *)(wrap + 80) = 0u;
        req[2] = (unsigned int)gpio_init_hw(ctx);
        break;
    case 7u:
        req[2] = (unsigned int)gpio_deinit_hw();
        break;
    case 100u:
        gpio_save_int_masks((const unsigned char *)ctx[1]);
        break;
    case 101u:
        gpio_restore_int_masks((unsigned char *)ctx[1]);
        break;
    case 1001u: {
        unsigned char *cfg = (unsigned char *)req[4];
        if (cfg == 0) {
            req[2] = (unsigned int)-15;
            break;
        }
        if (cfg[0] != 2u) {
            if (cfg[0] == 1u)
                GPIO_REG8_U(base, GPIO_DIRECTION, raw_pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_DIRECTION, raw_pin) | (1u << (raw_pin & 7u)));
            else
                GPIO_REG8_U(base, GPIO_DIRECTION, raw_pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_DIRECTION, raw_pin) & ~(1u << (raw_pin & 7u)));
        }
        if (cfg[1] != 2u) {
            if (cfg[1] == 1u)
                GPIO_REG8_U(base, GPIO_INVERT, raw_pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_INVERT, raw_pin) | (1u << (raw_pin & 7u)));
            else
                GPIO_REG8_U(base, GPIO_INVERT, raw_pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_INVERT, raw_pin) & ~(1u << (raw_pin & 7u)));
        }
        if (cfg[2] != 2u) {
            if (cfg[2] == 1u)
                GPIO_REG8_U(base, GPIO_STICKY, raw_pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_STICKY, raw_pin) | (1u << (raw_pin & 7u)));
            else
                GPIO_REG8_U(base, GPIO_STICKY, raw_pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_STICKY, raw_pin) & ~(1u << (raw_pin & 7u)));
        }
        /* ROM quirk: checks cfg[2] != 2 instead of cfg[3] != 2 before updating GPIO_REG_24 from cfg[3]. */
        if (cfg[2] != 2u) {
            if (cfg[3] == 1u)
                GPIO_REG8_U(base, GPIO_REG_24, raw_pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_REG_24, raw_pin) | (1u << (raw_pin & 7u)));
            else
                GPIO_REG8_U(base, GPIO_REG_24, raw_pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_REG_24, raw_pin) & ~(1u << (raw_pin & 7u)));
        }
        if (*(void **)(cfg + 4) != 0) {
            unsigned int prev = 0u;
            req[2] = (unsigned int)isrmgr_register_slot(raw_pin, *(void **)(cfg + 4), &prev);
        }
        break;
    }
    case 1002u:
        if (((unsigned char)req[4]) == 1u)
            GPIO_REG8_U(base, GPIO_DIRECTION, pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_DIRECTION, pin) | (1u << (pin & 7u)));
        else
            GPIO_REG8_U(base, GPIO_DIRECTION, pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_DIRECTION, pin) & ~(1u << (pin & 7u)));
        break;
    case 1003u:
        if (((unsigned char)req[4]) == 1u)
            GPIO_REG8_U(base, GPIO_INVERT, pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_INVERT, pin) | (1u << (pin & 7u)));
        else
            GPIO_REG8_U(base, GPIO_INVERT, pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_INVERT, pin) & ~(1u << (pin & 7u)));
        break;
    case 1004u:
        if (((unsigned char)req[4]) == 1u)
            GPIO_REG8_U(base, GPIO_STICKY, pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_STICKY, pin) | (1u << (pin & 7u)));
        else
            GPIO_REG8_U(base, GPIO_STICKY, pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_STICKY, pin) & ~(1u << (pin & 7u)));
        break;
    case 1005u:
        if (((unsigned char)req[4]) == 1u)
            GPIO_REG8_U(base, GPIO_REG_24, pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_REG_24, pin) | (1u << (pin & 7u)));
        else
            GPIO_REG8_U(base, GPIO_REG_24, pin) = (unsigned char)(GPIO_REG8_U(base, GPIO_REG_24, pin) & ~(1u << (pin & 7u)));
        break;
    case 1006u:
        GPIO_REG8_U(base, GPIO_OUTPUT, pin) = (((unsigned char)req[4]) == 0u)
            ? (unsigned char)(GPIO_REG8_U(base, GPIO_OUTPUT, pin) & ~(1u << (pin & 7u)))
            : (unsigned char)(GPIO_REG8_U(base, GPIO_OUTPUT, pin) | (1u << (pin & 7u)));
        break;
    case 1007u:
        req[3] = ((GPIO_REG8_U(base, GPIO_INPUT, pin)) >> (pin & 7u)) & 1u;
        break;
    case 1008u:
        req[3] = (unsigned char)(((int)(GPIO_REG8_U(base, GPIO_INT_PENDING, pin) & (1u << (pin & 7u)))) >> (pin & 7u));
        break;
    case 1009u:
        req[3] = (unsigned char)(((int)(GPIO_REG8_U(base, GPIO_INT_STATUS, pin) & (1u << (pin & 7u)))) >> (pin & 7u));
        break;
    case 1010u:
        GPIO_REG8_U(base, GPIO_INT_STATUS, pin) = (unsigned char)(1u << (pin & 7u));
        break;
    case 1011u:
        GPIO_REG8_U(base, GPIO_INT_STATUS, pin) = (unsigned char)(1u << (pin & 7u));
        GPIO_REG8_U(base, GPIO_INT_ENABLE, pin) = (unsigned char)(1u << (pin & 7u));
        break;
    case 1012u:
        GPIO_REG8_U(base, GPIO_INT_DISABLE, pin) = (unsigned char)(1u << (pin & 7u));
        GPIO_REG8_U(base, GPIO_INT_STATUS, pin) = (unsigned char)(1u << (pin & 7u));
        break;
    case 1013u:
        req[3] = pin;
        break;
    case 1014u:
        if (req[4] != 0u)
            gpio_snapshot_regs((const unsigned char *)base, (unsigned char *)req[4]);
        else
            req[2] = (unsigned int)-15;
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

void *gpio_get_handle(void)
{
    if (!g_gpio_state[5])
        g_gpio_state[5] = (unsigned int)drv_open(18, -1);
    return (void *)g_gpio_state[5];
}

int gpio_ioctl(struct DrvReq *req)
{
    void *h = gpio_get_handle();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

int gpio_get_snapshot(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3F6u;
    req.timeout = 0;
    req.arg0 = 0;
    req.arg1 = (unsigned int)ptr;
    return gpio_ioctl(&req);
}

int gpio_get_pin_number(unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(arg))
        return -113;
    req.cmd = 0x3F5u;
    req.arg0 = arg;
    req.timeout = 0;
    req.arg1 = 0;
    if (gpio_ioctl(&req) != 0)
        return -113;
    return (int)req.arg0;
}

/* disable the interrupt of a GPIO and acknowledge it. */
int gpio_int_disable(unsigned int slot)
{
    struct DrvReq req;
    if (!gpio_is_valid(slot))
        return -113;
    req.cmd = 0x3F4u;
    req.arg0 = slot;
    req.timeout = 0;
    req.arg1 = 0;
    return gpio_ioctl(&req);
}

/* acknowledge a GPIO interrupt and enable it. */
int gpio_int_enable(unsigned int slot)
{
    struct DrvReq req;
    if (!gpio_is_valid(slot))
        return -113;
    req.cmd = 0x3F3u;
    req.arg0 = slot;
    req.timeout = 0;
    req.arg1 = 0;
    return gpio_ioctl(&req);
}

/* acknowledge a GPIO interrupt. */
int gpio_int_ack(unsigned int slot)
{
    struct DrvReq req;
    if (!gpio_is_valid(slot))
        return -113;
    req.cmd = 0x3F2u;
    req.arg0 = slot;
    req.timeout = 0;
    req.arg1 = 0;
    return gpio_ioctl(&req);
}

int gpio_int_raw(unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(arg))
        return 143;
    req.cmd = 0x3F1u;
    req.arg0 = arg;
    req.timeout = 0;
    if (gpio_ioctl(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

int gpio_int_pending(unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(arg))
        return 143;
    req.cmd = 0x3F0u;
    req.arg0 = arg;
    req.timeout = 0;
    if (gpio_ioctl(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

int gpio_get_input(unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(arg))
        return 143;
    req.cmd = 0x3EFu;
    req.arg0 = arg;
    req.timeout = 0;
    if (gpio_ioctl(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

int gpio_set_output(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(slot))
        return -113;
    req.cmd = 0x3EEu;
    req.timeout = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return gpio_ioctl(&req);
}

int gpio_set_reg24(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(slot))
        return -113;
    req.cmd = 0x3EDu;
    req.timeout = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return gpio_ioctl(&req);
}

int gpio_set_sticky(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(slot))
        return -113;
    req.cmd = 0x3ECu;
    req.timeout = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return gpio_ioctl(&req);
}

int gpio_set_invert(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(slot))
        return -113;
    req.cmd = 0x3EBu;
    req.timeout = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return gpio_ioctl(&req);
}

int gpio_set_direction(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!gpio_is_valid(slot))
        return -113;
    req.cmd = 0x3EAu;
    req.timeout = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return gpio_ioctl(&req);
}

/* set direction, inversion, stickiness and interrupt handler of a GPIO at once. */
int gpio_configure(unsigned int a, void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3E9u;
    req.timeout = 0;
    req.arg0 = a;
    req.arg1 = (unsigned int)ptr;
    return gpio_ioctl(&req);
}
