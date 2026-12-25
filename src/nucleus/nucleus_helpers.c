/* Clean-room Nucleus PLUS C helpers reconstructed from disassembly. */

#include "nucleus.h"

extern void vic_disable_irq(int idx);
extern int sub_000098B4(void *p);
extern int sub_000099FC(void *p);
extern int sub_00009AD0(void *p);
extern void sub_0000AC8C(void *task, unsigned int reason, unsigned int a, unsigned int b, unsigned int ticks);
extern int sub_00009E48(void *p);
extern void sub_00017240(void *p);
extern void *nu_alloc_17af0(unsigned int size);
extern void memcpy_thunk(void *dst, const void *src, unsigned int len);

/* 0x00009658: invoke function pointers in [0xA4028B9C..0xA4028BA8). */
void run_init_array(void)
{
    void (**fn)(void) = (void (**)(void))&g_init_array_start;
    void (**end)(void) = (void (**)(void))&g_init_array_end;

    while (fn < end) {
        (*fn)();
        fn++;
    }
}

/* 0x00009684 */
void nu_nop_9684(void) {}

/* 0x000096B4 */
unsigned int nu_elapsed_ticks(void)
{
    return rtos_get_clock() - g_nu_tick_start;
}

/* 0x0000988C: remove suspended node from owner's wait list at +0x24. */
void nu_cleanup_wait_988c(struct NuWaitNode *n)
{
    unsigned char *owner = n->owner;
    n->status_14 = -50;
    (*(unsigned int *)(owner + 0x20))--;
    CSC_Remove_From_List((struct NuNode **)(owner + 0x24), (struct NuNode *)n);
}

/* 0x00009E18: remove suspended node from owner's wait list at +0x40. */
void nu_cleanup_wait_9e18(struct NuWaitNode *n)
{
    unsigned char *owner = n->owner;
    n->status_1c = -50;
    n->field_18 = 0;
    (*(unsigned int *)(owner + 0x3C))--;
    CSC_Remove_From_List((struct NuNode **)(owner + 0x40), (struct NuNode *)n);
}

/* 0x0000A64C */
unsigned int nu_check_stack_get_f720(void)
{
    rtos_check_stack();
    return g_nu_f720;
}

/* 0x0000A808: return current thread if its ID is "HISR", else NULL. */
void *nu_current_hisr(void)
{
    unsigned int *cur = (unsigned int *)g_nu_cur_thread;

    if (!cur)
        return 0;
    if (cur[3] == 0x48495352u)
        return cur;
    return 0;
}

/* 0x00016758: atomically store (a, b) into g_nu_ee4c under protection lock. */
void nu_set_pair_ee4c(int idx, unsigned int a, unsigned int b)
{
    rtos_protect(&g_nu_ee4c[0x30 / 4]);
    g_nu_ee4c[idx + 6] = b;
    g_nu_ee4c[idx] = a;
    rtos_unprotect();
}

/* 0x00016A20: mask DMA IRQ 3 and activate DMA_HISR. */
void dma_hisr_trigger(void)
{
    vic_disable_irq(3);
    rtos_activate_hisr(g_dma_hisr_obj);
}

/* 0x00016AA0: check stack then invoke obj->cb(obj, arg). */
int nu_invoke_cb_16aa0(unsigned int *obj, unsigned int arg)
{
    rtos_check_stack();
    ((int (*)(unsigned int *, unsigned int))obj[9])(obj, arg);
    return 0;
}

/* 0x00016BBC: remove driver from created list and decrement count. */
int nu_delete_driver_16bbc(unsigned int *drv)
{
    rtos_check_stack();
    rtos_protect(&g_nu_fcb8);
    drv[8] = 0;
    CSC_Remove_From_List((struct NuNode **)&g_nu_fcc4, (struct NuNode *)drv);
    g_nu_fcc0--;
    rtos_unprotect();
    return 0;
}

/* 0x00016CB4 */
unsigned int nu_check_stack_get_fcc0(void)
{
    rtos_check_stack();
    return g_nu_fcc0;
}

/* 0x00016DB0: remove suspended node from owner's wait list at +0x38. */
void nu_cleanup_wait_16db0(struct NuWaitNode *n)
{
    unsigned char *owner = n->owner;
    n->field_18 = (unsigned int)-50;
    n->status_14 = 0;
    (*(unsigned int *)(owner + 0x34))--;
    CSC_Remove_From_List((struct NuNode **)(owner + 0x38), (struct NuNode *)n);
}

/* 0x000172C4 */
void nu_call_17240_if_linked(unsigned int *obj)
{
    if (obj[3])
        sub_00017240(obj);
}

/* 0x00017A90 */
void nu_set_fe44_on_9e48(void *p)
{
    if (sub_00009E48(p))
        g_ncs_fe44 = 3;
}

/* 0x0001A834 */
int nu_wrap_98b4(void *p)
{
    return sub_000098B4(p) ? -1 : 0;
}

/* 0x0001A848 */
int nu_wrap_99fc(void *p)
{
    int r = sub_000099FC(p);
    if (r == 0) return 0;
    if (r != -50) return -1;
    return 1;
}

/* 0x0001A868 */
int nu_wrap_9ad0_free(void *p)
{
    int r = sub_00009AD0(p);
    if (r != 0)
        return -1;
    nu_set_fe44_on_9e48(p);
    return 0;
}

/* 0x0000AF04: sleep current Nucleus task for the given tick count. */
void nu_sleep_task(unsigned int ticks)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    sub_0000AC8C(g_nu_cur_thread, 2u, 0u, 0u, ticks);
    rtos_unprotect();
}

/* 0x0000AF4C: terminate Nucleus task unconditionally. */
int nu_terminate_task(void *task)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    sub_0000AC8C(task, 1u, 0u, 0u, 0xFFFFFFFFu);
    rtos_unprotect();
    return 0;
}

/* 0x0000B478: remove object from Nucleus list g_nu_fb94 and clear created flag. */
int nu_delete_obj_b478(unsigned int *obj)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f788);
    CSC_Remove_From_List(&g_nu_fb94, (struct NuNode *)obj);
    g_nu_f778--;
    obj[3] = 0;
    rtos_unprotect();
    return 0;
}

/* 0x00007F70: configure object buffer/size under Nucleus protection lock. */
int sub_00007F70(unsigned int *obj, unsigned int a2, unsigned int a3)
{
    if (!a2 || !a3)
        return -11;
    rtos_protect(obj);
    obj[2] = a2;
    obj[3] = a3;
    obj[6] = 0;
    obj[4] = 0;
    obj[5] = 0;
    rtos_unprotect();
    return 0;
}

/* 0x0000A770: collect up to max pointers from circular list at g_nu_f724. */
unsigned int sub_0000A770(unsigned int *out, unsigned int max)
{
    unsigned int n = 0;
    unsigned int cur;

    rtos_check_stack();
    rtos_protect(&g_nu_f728);
    cur = g_nu_f724;
    while (cur && n < max) {
        out[n++] = cur;
        cur = *(unsigned int *)(cur + 4);
        if (cur == g_nu_f724)
            cur = 0;
    }
    rtos_unprotect();
    return n;
}

/* 0x00016CCC: collect up to max pointers from circular list at g_nu_fcc4. */
unsigned int sub_00016CCC(unsigned int *out, unsigned int max)
{
    unsigned int n = 0;
    unsigned int cur;

    rtos_check_stack();
    rtos_protect(&g_nu_fcb8);
    cur = (unsigned int)g_nu_fcc4;
    while (cur && n < max) {
        out[n++] = cur;
        cur = *(unsigned int *)(cur + 4);
        if (cur == (unsigned int)g_nu_fcc4)
            cur = 0;
    }
    rtos_unprotect();
    return n;
}

/* 0x00017B34: reallocate block via nu_alloc_17af0, copying up to old size. */
void *sub_00017B34(void *ptr, unsigned int new_size)
{
    void *np = nu_alloc_17af0(new_size);

    if (ptr && np) {
        unsigned int old_size = *(unsigned int *)((unsigned char *)ptr - 16) - (unsigned int)ptr;
        if (old_size > new_size)
            old_size = new_size;
        memcpy_thunk(np, ptr, old_size);
        nu_set_fe44_on_9e48(ptr);
    }
    return np;
}
