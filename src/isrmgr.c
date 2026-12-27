/* CFLAGS: -Os -fno-strict-aliasing -fno-tree-dominator-opts */
/* IRQ slot manager (ISRMGR, 0x00002B5C..0x00002D98). */

struct IsrMgr {
    unsigned int init;
    struct {
        unsigned int id;
        unsigned int cb;
    } slots[33];
    unsigned int sema[10];
    unsigned char prio;
    unsigned char pad[3];
    unsigned int hisr[22];
    unsigned char stack[4096];
};

extern unsigned int g_irq_tbl_9438[];
extern unsigned char g_hisr_9570[];
#define g_isrmgr (*(struct IsrMgr *)g_irq_tbl_9438)

extern int Hisr_Create(void *hisr, const char *name, void (*entry)(void),
                       unsigned int prio, void *stack, unsigned int stack_size);
extern int Sem_Create(void *sem, const char *name, unsigned int init_val, unsigned int susp_type);
extern int Sem_Obtain(void *sem, int suspend);
extern int Sem_Release(void *sem);
extern int Sem_Delete(void *sem);
extern int Lisr_Register(int vec, unsigned int entry, unsigned int *old_out);
extern int nu_delete_obj_b478(void *obj);
extern unsigned int vic_get_irq_bit(int irq);
extern void vic_select_irq(int irq);
extern void vic_enable_irq(int irq);
extern void vic_disable_irq(int irq);
extern void rtos_activate_hisr(void *hisr);
extern int drv18_cmd_3f0(unsigned char idx);
extern void drv18_cmd_3f2(unsigned char idx);
extern void drv18_cmd_3f4(unsigned char idx);
extern unsigned int drv18_cmd_3f5(unsigned int slot);

void hisr_2d7c_trigger(void);
void isrmgr_hisr_handler(void);

/* 0x00002B5C: tear down IRQ slot manager, disable IRQ 8, delete semaphore. */
int isrmgr_deinit(void)
{
    int r = (int)g_isrmgr.init;
    unsigned int prev = 0u;

    if (!r)
        return 0;
    r = Lisr_Register((int)vic_get_irq_bit(8), 0u, &prev);
    if (r == 0) {
        nu_delete_obj_b478(g_isrmgr.hisr);
        vic_disable_irq(8);
        r = Sem_Obtain(g_isrmgr.sema, -1);
        if (r == 0) {
            int i;
            for (i = 0; i < 33; i++) {
                g_isrmgr.slots[i].cb = 0u;
                g_isrmgr.slots[i].id = 255u;
            }
            r = Sem_Release(g_isrmgr.sema);
            if (r == 0)
                r = Sem_Delete(g_isrmgr.sema);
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
    r = Sem_Obtain(g_isrmgr.sema, -1);
    if (r == 0) {
        if (old_out)
            *old_out = g_isrmgr.slots[slot].cb;
        g_isrmgr.slots[slot].cb = handler;
        g_isrmgr.slots[slot].id = drv18_cmd_3f5(slot);
        return Sem_Release(g_isrmgr.sema);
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
    rc = Hisr_Create(g_isrmgr.hisr, "ioHISR", isrmgr_hisr_handler,
                      g_isrmgr.prio, g_isrmgr.stack, 4096u);
    if (rc != 0)
        return rc;
    rc = Sem_Create(g_isrmgr.sema, "ISRMGR", 1u, 6u);
    if (rc != 0) {
        nu_delete_obj_b478(g_isrmgr.hisr);
        return rc;
    }
    rc = Lisr_Register((int)vic_get_irq_bit(8), (unsigned int)hisr_2d7c_trigger, &prev);
    if (rc != 0) {
        nu_delete_obj_b478(g_isrmgr.hisr);
        Sem_Delete(g_isrmgr.sema);
        return rc;
    }
    {
        int i;
        for (i = 0; i < 33; i++) {
            g_isrmgr.slots[i].cb = 0u;
            g_isrmgr.slots[i].id = 255u;
        }
    }
    vic_select_irq(8);
    vic_enable_irq(8);
    g_isrmgr.init = 1u;
    return 0;
}

/* 0x00002D7C: mask IRQ 8 and activate HISR at 0xA4029570. */
void hisr_2d7c_trigger(void)
{
    vic_disable_irq(8);
    rtos_activate_hisr(&g_hisr_9570);
}

/* 0x00002D98: run active IRQ slot handlers (0..32) and enable VIC IRQ 8. */
void isrmgr_hisr_handler(void)
{
    unsigned int i;

    for (i = 0u; i < 33u; i++) {
        unsigned char idx = (unsigned char)i;
        if (drv18_cmd_3f0(idx) == 1) {
            void (*cb)(unsigned int) = (void (*)(unsigned int))g_isrmgr.slots[idx].cb;
            if (cb) {
                cb(idx);
            } else {
                drv18_cmd_3f4(idx);
                drv18_cmd_3f2(idx);
            }
        }
    }
    vic_enable_irq(8);
}
