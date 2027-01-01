/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* timer driver (6): delays, SP804 save and restore, polling with a timeout. */

#include "rom_misc.h"

extern volatile unsigned int g_timer2[];
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);

void timer_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    unsigned int *priv;
    int cmd;

    if (!drv || !req)
        return;
    priv = (unsigned int *)drv[7];
    if (!priv)
        return;
    cmd = (int)req[0];
    req[2] = 0u;
    switch (cmd) {
    case 1:
        priv[5] = req[7];
        priv[6] = req[4];
        return;
    case 6:
    case 7:
    case 100:
    case 101:
        return;
    case 1001: {
        unsigned short *p = (unsigned short *)req[9];
        if (!p) {
            req[2] = (unsigned int)-1;
            return;
        }
        *p = (unsigned short)timer2_read_inv16();
        return;
    }
    case 1002: {
        unsigned short *p = (unsigned short *)req[9];
        if (!p) {
            req[2] = (unsigned int)-1;
            return;
        }
        delay_ms(*p);
        return;
    }
    default:
        req[2] = (unsigned int)-6;
        return;
    }
}

/* read inverted low 16 bits of timer2 register +0x24. */
unsigned int timer2_read_inv16(void)
{
    return (unsigned short)(~g_timer2[9]);
}

unsigned int timer2_read_inv16_thunk(void) { return timer2_read_inv16(); }

/* busy-wait delay using 32.768 kHz SP804 timer2. */
void delay_ms(unsigned int ms)
{
    unsigned int start = timer2_read_inv16();
    unsigned short ticks = (unsigned short)__aeabi_uidiv(ms << 15, 1000u);
    if (ticks == 0)
        return;
    while ((unsigned short)(timer2_read_inv16() - start) < ticks)
        ;
}

void delay_ms_thunk(unsigned int ms) { delay_ms(ms); }

/* snapshot 3 SP804 dual-timer blocks and clear enable bit 7. */
void timer_save_sp804_all(unsigned int *out)
{
    unsigned int bases[3] = { 0x90010000u, 0x900C0000u, 0x900D0000u };
    unsigned char i;
    unsigned char j;
    unsigned char idx = 0;

    if (out == 0)
        return;
    for (i = 0; i < 3; i++) {
        unsigned int b = bases[i];

        out[i + 12] = *(volatile unsigned int *)(b + 0x80u);
        for (j = 0; j < 2; j++) {
            out[idx] = *(volatile unsigned int *)(b + (j == 0 ? 0x08u : 0x28u));
            out[idx + 6] = *(volatile unsigned int *)(b + (j ? 0x20u : 0x00u));
            *(volatile unsigned int *)(b + (j == 0 ? 0x08u : 0x28u)) &= ~0x80u;
            idx++;
        }
    }
}

/* write back the SP804 registers saved by timer_save_sp804_all. */
void timer_restore_sp804_all(const unsigned int *in)
{
    unsigned int bases[3] = { 0x90010000u, 0x900C0000u, 0x900D0000u };
    unsigned char i;
    unsigned char idx = 0;

    if (in == 0)
        return;
    for (i = 0; i < 3; i++) {
        volatile unsigned int *t = (volatile unsigned int *)bases[i];

        t[0x80 / 4] = in[i + 12];
        t[0x08 / 4] = in[idx];
        t[0x00 / 4] = in[idx + 6];
        idx++;
        t[0x28 / 4] = in[idx];
        t[0x20 / 4] = in[idx + 6];
        idx++;
    }
}

/* poll pred(arg) until nonzero or timer2-based timeout expires. */
int poll_until_timeout(int (*pred)(void *), void *arg, unsigned int timeout)
{
    unsigned int t0 = timer2_read_inv16();
    int r = 0;

    while (!r && timeout > (unsigned short)(timer2_read_inv16() - t0))
        r = pred(arg);
    if (!r)
        r = pred(arg);
    return r;
}
