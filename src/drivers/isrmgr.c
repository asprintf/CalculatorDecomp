/* CFLAGS: -Os -fstack-protector */
/* GPIO interrupt manager (ISRMGR): one handler per GPIO. */

#include "isrmgr.h"
#include "gpio.h"
#include "nucleus/nucleus.h"
#include "vic.h"


struct IsrSlot {
    unsigned int id;
    void (*cb)();
};

struct IsrMgr {
    unsigned int init;
    struct IsrSlot slots[GPIO_COUNT];
    unsigned int sema[10];
    unsigned char prio;
    unsigned char pad[3];
    unsigned int hisr[22];
    unsigned char stack[4096];
};

extern struct IsrMgr g_isrmgr;
extern unsigned char g_isrmgr_hisr[];

/* remove the handler of a GPIO. */
int isrmgr_clear_slot(unsigned int slot)
{
    if (g_isrmgr.init == 0u)
        return -110;
    if (slot >= GPIO_COUNT)
        return -112;
    g_isrmgr.slots[slot].id = 255u;
    g_isrmgr.slots[slot].cb = 0;
    return 0;
}

/* copy out the pin number and handler of a GPIO. */
int isrmgr_get_slot(unsigned int slot, struct IsrSlot *out)
{
    if (g_isrmgr.init == 0u)
        return -110;
    if (slot >= GPIO_COUNT)
        return -112;
    if (!out)
        return -15;
    out->id = g_isrmgr.slots[slot].id;
    out->cb = g_isrmgr.slots[slot].cb;
    return 0;
}

/* tear down IRQ slot manager, disable IRQ 8, delete semaphore. */
int isrmgr_deinit(void)
{
    int r = (int)g_isrmgr.init;
    void (*prev)();

    if (!r)
        return 0;
    r = TCC_Register_LISR((int)vic_get_irq_bit(8), 0, &prev);
    if (r == 0) {
        TCC_Delete_HISR(g_isrmgr.hisr);
        vic_disable_irq(8);
        r = SMC_Obtain_Semaphore(g_isrmgr.sema, -1);
        if (r == 0) {
            int i;
            for (i = 0; i < GPIO_COUNT; i++) {
                g_isrmgr.slots[i].id = 255u;
                g_isrmgr.slots[i].cb = 0;
            }
            r = SMC_Release_Semaphore(g_isrmgr.sema);
            if (r == 0)
                r = SMC_Delete_Semaphore(g_isrmgr.sema);
            g_isrmgr.init = 0u;
        }
    }
    return r;
}

/* set the interrupt handler of a GPIO and return the old one. */
int isrmgr_register_slot(unsigned int slot, void (*handler)(), void (**old_out)())
{
    int r;

    if (g_isrmgr.init == 0u)
        return -110;
    if (slot >= GPIO_COUNT)
        return -112;
    r = SMC_Obtain_Semaphore(g_isrmgr.sema, -1);
    if (r == 0) {
        if (old_out)
            *old_out = g_isrmgr.slots[slot].cb;
        g_isrmgr.slots[slot].cb = handler;
        g_isrmgr.slots[slot].id = gpio_get_pin_number(slot);
        return SMC_Release_Semaphore(g_isrmgr.sema);
    }
    return r;
}

/* initialize ISRMGR HISR, semaphore, IRQ 8 handler, and slot table. */
int isrmgr_init(void)
{
    int rc;
    void (*prev)();

    if (g_isrmgr.init != 0u)
        return -111;
    rc = TCC_Create_HISR(g_isrmgr.hisr, "ioHISR", isrmgr_hisr_handler,
                      g_isrmgr.prio, g_isrmgr.stack, 4096u);
    if (rc != 0)
        return rc;
    rc = SMC_Create_Semaphore(g_isrmgr.sema, "ISRMGR", 1u, 6u);
    if (rc != 0) {
        TCC_Delete_HISR(g_isrmgr.hisr);
        return rc;
    }
    rc = TCC_Register_LISR((int)vic_get_irq_bit(8), isrmgr_hisr_trigger, &prev);
    if (rc != 0) {
        TCC_Delete_HISR(g_isrmgr.hisr);
        SMC_Delete_Semaphore(g_isrmgr.sema);
        return rc;
    }
    {
        int i;
        for (i = 0; i < GPIO_COUNT; i++) {
            g_isrmgr.slots[i].id = 255u;
            g_isrmgr.slots[i].cb = 0;
        }
    }
    vic_select_irq(8);
    vic_enable_irq(8);
    g_isrmgr.init = 1u;
    return 0;
}

/* mask the GPIO interrupt and start the HISR. */
void isrmgr_hisr_trigger(void)
{
    vic_disable_irq(8);
    TCT_Activate_HISR(&g_isrmgr_hisr);
}

/* run the handler of each GPIO with a pending interrupt; without a handler, disable and acknowledge it. */
void isrmgr_hisr_handler(void)
{
    unsigned int slot;
    int i;

    for (i = 0, slot = 0; i < GPIO_COUNT; i++, slot = (unsigned char)(slot + 1)) {
        if (gpio_int_pending(slot) == 1) {
            void (*cb)() = g_isrmgr.slots[slot].cb;

            if (cb) {
                cb(slot);
            } else {
                gpio_int_disable(slot);
                gpio_int_ack(slot);
            }
        }
    }
    vic_enable_irq(8);
}
