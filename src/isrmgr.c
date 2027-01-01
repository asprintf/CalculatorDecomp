/* CFLAGS: -Os */
/* IRQ slot manager (ISRMGR, 0x00002B5C..0x00002D98). */

#include "vic.h"
#include "nucleus/nucleus.h"
#include "drv.h"
#include "rom_misc.h"

struct IsrSlot {
    unsigned int id;
    unsigned int cb;
};

struct IsrMgr {
    unsigned int init;
    struct IsrSlot slots[33];
    unsigned int sema[10];
    unsigned char prio;
    unsigned char pad[3];
    unsigned int hisr[22];
    unsigned char stack[4096];
};

extern struct IsrMgr g_irq_tbl_9438;
extern unsigned char g_hisr_9570[];
#define g_isrmgr g_irq_tbl_9438


void isrmgr_hisr_trigger(void);
void isrmgr_hisr_handler(void);

/* 0x00002AD8: remove the handler from an IRQ slot. */
int isrmgr_clear_slot(unsigned int slot)
{
    if (g_isrmgr.init == 0u)
        return -110;
    if (slot > 32u)
        return -112;
    g_isrmgr.slots[slot].id = 255u;
    g_isrmgr.slots[slot].cb = 0u;
    return 0;
}

/* 0x00002B14: copy out the contents of an IRQ slot. */
int isrmgr_get_slot(unsigned int slot, struct IsrSlot *out)
{
    if (g_isrmgr.init == 0u)
        return -110;
    if (slot > 32u)
        return -112;
    if (!out)
        return -15;
    out->id = g_isrmgr.slots[slot].id;
    out->cb = g_isrmgr.slots[slot].cb;
    return 0;
}

/* 0x00002B5C: tear down IRQ slot manager, disable IRQ 8, delete semaphore. */
int isrmgr_deinit(void)
{
    int r = (int)g_isrmgr.init;
    unsigned int prev;

    if (!r)
        return 0;
    r = TCC_Register_LISR((int)vic_get_irq_bit(8), 0u, &prev);
    if (r == 0) {
        TCC_Delete_HISR(g_isrmgr.hisr);
        vic_disable_irq(8);
        r = SMC_Obtain_Semaphore(g_isrmgr.sema, -1);
        if (r == 0) {
            int i;
            for (i = 0; i < 33; i++) {
                g_isrmgr.slots[i].id = 255u;
                g_isrmgr.slots[i].cb = 0u;
            }
            r = SMC_Release_Semaphore(g_isrmgr.sema);
            if (r == 0)
                r = SMC_Delete_Semaphore(g_isrmgr.sema);
            g_isrmgr.init = 0u;
        }
    }
    return r;
}

/* 0x00002C00: register handler in IRQ slot table under semaphore lock. */
int isrmgr_register_slot(unsigned int slot, unsigned int handler, unsigned int *old_out)
{
    int r;

    if (g_isrmgr.init == 0u)
        return -110;
    if (slot > 32u)
        return -112;
    r = SMC_Obtain_Semaphore(g_isrmgr.sema, -1);
    if (r == 0) {
        if (old_out)
            *old_out = g_isrmgr.slots[slot].cb;
        g_isrmgr.slots[slot].cb = handler;
        g_isrmgr.slots[slot].id = drv18_cmd_3f5(slot);
        return SMC_Release_Semaphore(g_isrmgr.sema);
    }
    return r;
}

/* 0x00002C7C: initialize ISRMGR HISR, semaphore, IRQ 8 handler, and slot table. */
int isrmgr_init(void)
{
    int rc;
    unsigned int prev;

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
    rc = TCC_Register_LISR((int)vic_get_irq_bit(8), (unsigned int)isrmgr_hisr_trigger, &prev);
    if (rc != 0) {
        TCC_Delete_HISR(g_isrmgr.hisr);
        SMC_Delete_Semaphore(g_isrmgr.sema);
        return rc;
    }
    {
        int i;
        for (i = 0; i < 33; i++) {
            g_isrmgr.slots[i].id = 255u;
            g_isrmgr.slots[i].cb = 0u;
        }
    }
    vic_select_irq(8);
    vic_enable_irq(8);
    g_isrmgr.init = 1u;
    return 0;
}

/* 0x00002D7C: mask IRQ 8 and activate HISR at 0xA4029570. */
void isrmgr_hisr_trigger(void)
{
    vic_disable_irq(8);
    TCT_Activate_HISR(&g_hisr_9570);
}

/* 0x00002D98: run active IRQ slot handlers (0..32) and enable VIC IRQ 8. */
void isrmgr_hisr_handler(void)
{
    unsigned int slot;
    int i;

    for (i = 0, slot = 0; i < 33; i++, slot = (unsigned char)(slot + 1)) {
        if (drv18_cmd_3f0(slot) == 1) {
            void (*cb)(unsigned int) = (void (*)(unsigned int))g_isrmgr.slots[slot].cb;

            if (cb) {
                cb(slot);
            } else {
                drv18_cmd_3f4(slot);
                drv18_cmd_3f2(slot);
            }
        }
    }
    vic_enable_irq(8);
}
