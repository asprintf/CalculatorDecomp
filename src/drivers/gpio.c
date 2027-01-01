/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* gpio driver (18): save, restore, interrupt setup, commands and client wrappers. */

#include "gpio.h"
#include "drv.h"
#include "isrmgr.h"

#define GPIO_BANK_OFF(pin) \
    ((pin) <= 7 ? 0x00u : (pin) <= 15 ? 0x40u : (pin) <= 23 ? 0x80u : (pin) <= 31 ? 0xC0u : 0x140u)
#define GPIO_BANK_OFF_U(pin) \
    ((pin) <= 7u ? 0x00u : (pin) <= 15u ? 0x40u : (pin) <= 23u ? 0x80u : (pin) <= 31u ? 0xC0u : 0x140u)
#define GPIO_REG8(base, off, pin) \
    (*(volatile unsigned char *)((unsigned int)(base) + (off) + GPIO_BANK_OFF(pin)))
#define GPIO_REG8_U(base, off, pin) \
    (*(volatile unsigned char *)((unsigned int)(base) + (off) + GPIO_BANK_OFF_U(pin)))

extern unsigned int g_arr_9420[];

/* return 1 if IRQ slot index is within 0..32. */
int is_valid_slot_32(unsigned int slot)
{
    return slot <= 32U;
}

/* snapshot 5 spaced bytes from base+8 into g_arr_9420[0..4]. */
void gpio_save_row_bytes(const unsigned char *base)
{
    unsigned short pin;

    for (pin = 0u; pin < 40u; pin = (unsigned short)(pin + 8u))
        g_arr_9420[pin >> 3] = GPIO_REG8(base, 8u, pin);
}

/* copy 5 low bytes from g_arr_9420 into dst[8 + {0,64,128,192,320}]. */
unsigned char *gpio_restore_row_bytes(unsigned char *dst)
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
        *(volatile unsigned char *)((unsigned int)dst + 8u + off) = (unsigned char)g_arr_9420[pin >> 3];
    }
    return dst;
}

/* snapshot 5x9 bytes (skipping col 3) from strided register rows. */
void gpio_snapshot_rows(const unsigned char *src, unsigned char *dst)
{
    unsigned int i;

    for (i = 0; i < 5; i++) {
        int pin = (int)(i * 8u);
        unsigned char *row = dst + i * 10;
        row[0] = GPIO_REG8(src, 0u, pin);
        row[1] = GPIO_REG8(src, 4u, pin);
        row[2] = GPIO_REG8(src, 8u, pin);
        row[4] = GPIO_REG8(src, 16u, pin);
        row[5] = GPIO_REG8(src, 20u, pin);
        row[6] = GPIO_REG8(src, 24u, pin);
        row[7] = GPIO_REG8(src, 28u, pin);
        row[8] = GPIO_REG8(src, 32u, pin);
        row[9] = GPIO_REG8(src, 36u, pin);
    }
}

/* call optional callback, mark 5 spaced entries at +4/+12 with 0xFF, init ISRMGR. */
int gpio_hw_init_isrmgr(unsigned int *obj)
{
    void (*cb)(void) = (void (*)(void))obj[2];
    unsigned char *base = (unsigned char *)obj[1];
    short pin;

    if (cb)
        cb();
    for (pin = 0; pin < 40; pin = (short)(pin + 8)) {
        GPIO_REG8(base, 12u, pin) = 0xFFu;
        GPIO_REG8(base, 4u, pin) = 0xFFu;
    }
    return isrmgr_init();
}

int thunk_isrmgr_deinit(void) { return isrmgr_deinit(); }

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
        req[2] = (unsigned int)gpio_hw_init_isrmgr(ctx);
        break;
    case 7u:
        req[2] = (unsigned int)thunk_isrmgr_deinit();
        break;
    case 100u:
        gpio_save_row_bytes((const unsigned char *)ctx[1]);
        break;
    case 101u:
        gpio_restore_row_bytes((unsigned char *)ctx[1]);
        break;
    case 1001u: {
        unsigned char *cfg = (unsigned char *)req[4];
        if (cfg == 0) {
            req[2] = (unsigned int)-15;
            break;
        }
        if (cfg[0] != 2u) {
            if (cfg[0] == 1u)
                GPIO_REG8_U(base, 16u, raw_pin) = (unsigned char)(GPIO_REG8_U(base, 16u, raw_pin) | (1u << (raw_pin & 7u)));
            else
                GPIO_REG8_U(base, 16u, raw_pin) = (unsigned char)(GPIO_REG8_U(base, 16u, raw_pin) & ~(1u << (raw_pin & 7u)));
        }
        if (cfg[1] != 2u) {
            if (cfg[1] == 1u)
                GPIO_REG8_U(base, 28u, raw_pin) = (unsigned char)(GPIO_REG8_U(base, 28u, raw_pin) | (1u << (raw_pin & 7u)));
            else
                GPIO_REG8_U(base, 28u, raw_pin) = (unsigned char)(GPIO_REG8_U(base, 28u, raw_pin) & ~(1u << (raw_pin & 7u)));
        }
        if (cfg[2] != 2u) {
            if (cfg[2] == 1u)
                GPIO_REG8_U(base, 32u, raw_pin) = (unsigned char)(GPIO_REG8_U(base, 32u, raw_pin) | (1u << (raw_pin & 7u)));
            else
                GPIO_REG8_U(base, 32u, raw_pin) = (unsigned char)(GPIO_REG8_U(base, 32u, raw_pin) & ~(1u << (raw_pin & 7u)));
        }
        /* ROM quirk: checks cfg[2] != 2 instead of cfg[3] != 2 before updating reg +0x24 from cfg[3]. */
        if (cfg[2] != 2u) {
            if (cfg[3] == 1u)
                GPIO_REG8_U(base, 36u, raw_pin) = (unsigned char)(GPIO_REG8_U(base, 36u, raw_pin) | (1u << (raw_pin & 7u)));
            else
                GPIO_REG8_U(base, 36u, raw_pin) = (unsigned char)(GPIO_REG8_U(base, 36u, raw_pin) & ~(1u << (raw_pin & 7u)));
        }
        if (*(void **)(cfg + 4) != 0) {
            unsigned int prev = 0u;
            req[2] = (unsigned int)isrmgr_register_slot(raw_pin, *(void **)(cfg + 4), &prev);
        }
        break;
    }
    case 1002u:
        if (((unsigned char)req[4]) == 1u)
            GPIO_REG8_U(base, 16u, pin) = (unsigned char)(GPIO_REG8_U(base, 16u, pin) | (1u << (pin & 7u)));
        else
            GPIO_REG8_U(base, 16u, pin) = (unsigned char)(GPIO_REG8_U(base, 16u, pin) & ~(1u << (pin & 7u)));
        break;
    case 1003u:
        if (((unsigned char)req[4]) == 1u)
            GPIO_REG8_U(base, 28u, pin) = (unsigned char)(GPIO_REG8_U(base, 28u, pin) | (1u << (pin & 7u)));
        else
            GPIO_REG8_U(base, 28u, pin) = (unsigned char)(GPIO_REG8_U(base, 28u, pin) & ~(1u << (pin & 7u)));
        break;
    case 1004u:
        if (((unsigned char)req[4]) == 1u)
            GPIO_REG8_U(base, 32u, pin) = (unsigned char)(GPIO_REG8_U(base, 32u, pin) | (1u << (pin & 7u)));
        else
            GPIO_REG8_U(base, 32u, pin) = (unsigned char)(GPIO_REG8_U(base, 32u, pin) & ~(1u << (pin & 7u)));
        break;
    case 1005u:
        if (((unsigned char)req[4]) == 1u)
            GPIO_REG8_U(base, 36u, pin) = (unsigned char)(GPIO_REG8_U(base, 36u, pin) | (1u << (pin & 7u)));
        else
            GPIO_REG8_U(base, 36u, pin) = (unsigned char)(GPIO_REG8_U(base, 36u, pin) & ~(1u << (pin & 7u)));
        break;
    case 1006u:
        GPIO_REG8_U(base, 20u, pin) = (((unsigned char)req[4]) == 0u)
            ? (unsigned char)(GPIO_REG8_U(base, 20u, pin) & ~(1u << (pin & 7u)))
            : (unsigned char)(GPIO_REG8_U(base, 20u, pin) | (1u << (pin & 7u)));
        break;
    case 1007u:
        req[3] = ((GPIO_REG8_U(base, 24u, pin)) >> (pin & 7u)) & 1u;
        break;
    case 1008u:
        req[3] = (unsigned char)(((int)(GPIO_REG8_U(base, 0u, pin) & (1u << (pin & 7u)))) >> (pin & 7u));
        break;
    case 1009u:
        req[3] = (unsigned char)(((int)(GPIO_REG8_U(base, 4u, pin) & (1u << (pin & 7u)))) >> (pin & 7u));
        break;
    case 1010u:
        GPIO_REG8_U(base, 4u, pin) = (unsigned char)(1u << (pin & 7u));
        break;
    case 1011u:
        GPIO_REG8_U(base, 4u, pin) = (unsigned char)(1u << (pin & 7u));
        GPIO_REG8_U(base, 8u, pin) = (unsigned char)(1u << (pin & 7u));
        break;
    case 1012u:
        GPIO_REG8_U(base, 12u, pin) = (unsigned char)(1u << (pin & 7u));
        GPIO_REG8_U(base, 4u, pin) = (unsigned char)(1u << (pin & 7u));
        break;
    case 1013u:
        req[3] = pin;
        break;
    case 1014u:
        if (req[4] != 0u)
            gpio_snapshot_rows((const unsigned char *)base, (unsigned char *)req[4]);
        else
            req[2] = (unsigned int)-15;
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

void *drv_get_handle_18(void)
{
    if (!g_arr_9420[5])
        g_arr_9420[5] = (unsigned int)drv_open(18, -1);
    return (void *)g_arr_9420[5];
}

int drv_ioctl_18(struct DrvReq *req)
{
    void *h = drv_get_handle_18();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

int drv18_cmd_3f6(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3F6u;
    req.flags = 0;
    req.arg0 = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_18(&req);
}

int drv18_cmd_3f5(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return -113;
    req.cmd = 0x3F5u;
    req.arg0 = arg;
    req.flags = 0;
    req.arg1 = 0;
    if (drv_ioctl_18(&req) != 0)
        return -113;
    return (int)req.arg0;
}

/* drv18 ioctl 0x3F4 for IRQ slot 0..32. */
int drv18_cmd_3f4(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F4u;
    req.arg0 = slot;
    req.flags = 0;
    req.arg1 = 0;
    return drv_ioctl_18(&req);
}

/* drv18 ioctl 0x3F3 for IRQ slot 0..32. */
int drv18_cmd_3f3(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F3u;
    req.arg0 = slot;
    req.flags = 0;
    req.arg1 = 0;
    return drv_ioctl_18(&req);
}

/* drv18 ioctl 0x3F2 for IRQ slot 0..32. */
int drv18_cmd_3f2(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F2u;
    req.arg0 = slot;
    req.flags = 0;
    req.arg1 = 0;
    return drv_ioctl_18(&req);
}

int drv18_cmd_3f1(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3F1u;
    req.arg0 = arg;
    req.flags = 0;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

int drv18_cmd_3f0(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3F0u;
    req.arg0 = arg;
    req.flags = 0;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

int drv18_cmd_3ef(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3EFu;
    req.arg0 = arg;
    req.flags = 0;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

int drv18_cmd_3ee(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3EEu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

int drv18_cmd_3ed(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3EDu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

int drv18_cmd_3ec(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3ECu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

int drv18_cmd_3eb(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3EBu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

int drv18_cmd_3ea(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3EAu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

/* drv18 ioctl 0x3E9 with non-NULL ptr check. */
int drv18_cmd_3e9(unsigned int a, void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3E9u;
    req.flags = 0;
    req.arg0 = a;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_18(&req);
}
