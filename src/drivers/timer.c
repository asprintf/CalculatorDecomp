/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* timer driver (6): delays, SP804 save and restore, polling with a timeout. */

#include "startup.h"
#include "drv.h"
#include "timer.h"

void timer_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    int cmd;

    if (!nu || !req)
        return;
    drv = (struct Driver *)nu->info;
    if (!drv)
        return;
    cmd = (int)req->cmd;
    req->status = 0;
    switch (cmd) {
    case 1:
        drv->pools[0] = (void *)req->len;
        drv->pools[1] = (void *)req->arg1;
        return;
    case 6:
    case 7:
    case 100:
    case 101:
        return;
    case 1001: {
        unsigned short *p = (unsigned short *)req->buf;
        if (!p) {
            req->status = -1;
            return;
        }
        *p = (unsigned short)timer2_read_inv16();
        return;
    }
    case 1002: {
        unsigned short *p = (unsigned short *)req->buf;
        if (!p) {
            req->status = -1;
            return;
        }
        delay_ms(*p);
        return;
    }
    default:
        req->status = -6;
        return;
    }
}

/* ticks of the 32.768 kHz timer, counting up (the timer itself counts down). */
unsigned int timer2_read_inv16(void)
{
    return (unsigned short)(~TIMER2->value2);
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

/* A register by offset: control at 0x08 and 0x28, load at 0x00 and 0x20. */
#define TIMER_REG(base, off)  (*(volatile unsigned int *)((base) + (off)))

/* snapshot 3 SP804 dual-timer blocks and clear enable bit 7. */
void timer_save_sp804_all(struct TimerSave *save)
{
    unsigned int bases[3] = { TIMER0_BASE, TIMER1_BASE, TIMER2_BASE };
    unsigned char i;
    unsigned char j;
    unsigned char idx = 0;

    if (save == 0)
        return;
    for (i = 0; i < 3; i++) {
        unsigned int base = bases[i];

        save->clock_select[i] = ((volatile struct TimerRegs *)base)->clock_select;
        for (j = 0; j < 2; j++) {
            save->control[idx] = TIMER_REG(base, j == 0 ? 0x08u : 0x28u);
            save->load[idx] = TIMER_REG(base, j ? 0x20u : 0x00u);
            TIMER_REG(base, j == 0 ? 0x08u : 0x28u) &= ~TIMER_CTRL_ENABLE;
            idx++;
        }
    }
}

/* write back the SP804 registers saved by timer_save_sp804_all. */
void timer_restore_sp804_all(const struct TimerSave *save)
{
    unsigned int bases[3] = { TIMER0_BASE, TIMER1_BASE, TIMER2_BASE };
    unsigned char i;
    unsigned char idx = 0;

    if (save == 0)
        return;
    for (i = 0; i < 3; i++) {
        volatile struct TimerRegs *t = (volatile struct TimerRegs *)bases[i];

        t->clock_select = save->clock_select[i];
        t->control1 = save->control[idx];
        t->load1 = save->load[idx];
        idx++;
        t->control2 = save->control[idx];
        t->load2 = save->load[idx];
        idx++;
    }
}

/* poll pred(arg) until nonzero or timer2-based timeout expires. */
int poll_until_timeout(int (*pred)(), void *arg, unsigned int timeout)
{
    unsigned int t0 = timer2_read_inv16();
    int r = 0;

    while (!r && timeout > (unsigned short)(timer2_read_inv16() - t0))
        r = pred(arg);
    if (!r)
        r = pred(arg);
    return r;
}
