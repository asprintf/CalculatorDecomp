/* Clean-room Nucleus PLUS C helpers reconstructed from disassembly. */

#include "nucleus.h"

extern void vic_disable_irq(int idx);
extern int sub_000098B4(void *p);
extern int sub_000099FC(void *p);
extern int sub_00009AD0(void *p);
extern void sub_0000AC8C(void *task, unsigned int reason, unsigned int a, unsigned int b, unsigned int ticks);
extern int sub_00009E48(void *p);
extern void sub_00017240(unsigned int *tmr);
extern void *nu_alloc_17af0(unsigned int size);
extern void memcpy_thunk(void *dst, const void *src, unsigned int len);
extern unsigned int nu_check_stack_get_fcc0(void);
extern int nu_invoke_cb_16aa0(unsigned int *obj, unsigned int arg);
extern void rtos_build_hisr_frame(void *hisr);
extern void rtos_set_cur_hisr(void *hisr);
extern void rtos_expire_timer(void *timer);
extern unsigned int g_nu_f794[];
extern unsigned int g_nu_fc4c;
extern unsigned int g_nu_fd50;
extern unsigned int g_nu_fc54;
extern unsigned char g_nu_fc20[];
extern unsigned int g_nu_fb9c[];
extern unsigned int g_nu_fc60;
extern unsigned int g_nu_f790;
extern unsigned int g_nu_fc5c;
extern unsigned char g_nu_f74c[];
extern unsigned int g_nu_fc50;
extern unsigned int g_nu_f730[];
extern unsigned int g_nu_f748;
extern unsigned int g_nu_f73c[];
extern unsigned int g_nu_fc64;
extern unsigned int g_nu_fc48;
extern unsigned int g_nu_f76c;
extern unsigned int g_nu_f770;
extern int startup_get_boot_flag(void);
extern unsigned int vic_get_handler(int vec);
extern void vic_set_handler(int vec, unsigned int h);
extern unsigned char g_dma_hisr_stack_eedc[];
extern unsigned int g_ncs_fe40;
extern void dma_irq_dispatch(void);
extern void dma_hisr_trigger(void);
extern unsigned int vic_get_irq_bit(int idx);
extern void vic_select_irq(int idx);
extern void vic_enable_irq(int idx);
extern unsigned char g_ncs_init_f6e0;
extern unsigned char g_ncs_sem1_fdf0[];
extern unsigned char g_ncs_sem2_fe18[];
extern unsigned char g_ncs_sem3_fdc8[];
extern void *memset(void *dst, int val, unsigned int n);
extern int nu_alloc_cb_a360(unsigned int handle, void **out, unsigned int size);
extern void zero_704_bytes(void *p);
extern void zero_3x20_1d700(void *p);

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

/* 0x00011C28: query up to 50 drivers with command 0x67, returning max byte value. */
unsigned int sub_00011C28(void)
{
    unsigned int *ptrs[50];
    unsigned int n = nu_check_stack_get_fcc0();
    unsigned int max = 0;
    unsigned int i;

    if (n > 50u)
        n = 50u;
    n = sub_00016CCC((unsigned int *)ptrs, n);
    for (i = 0; i < n; i++) {
        unsigned int *drv = ptrs[i];
        unsigned int *vt = (unsigned int *)drv[7];
        if (vt[0x5C / 4]) {
            unsigned int req[10];
            req[0] = 0x67u;
            req[3] = 0u;
            if (nu_invoke_cb_16aa0(drv, (unsigned int)req) == 0 && req[3] > max)
                max = req[3] & 0xFFu;
        }
    }
    return max;
}

/* 0x00011CB0: broadcast 40-byte request to up to 50 drivers (reverse if flag != 0). */
void sub_00011CB0(const void *req_in, int reverse)
{
    unsigned int *ptrs[50];
    unsigned int req[10];
    unsigned int n = nu_check_stack_get_fcc0();
    unsigned int i;
    int idx;

    if (n > 50u)
        n = 50u;
    n = sub_00016CCC((unsigned int *)ptrs, n);
    idx = reverse ? (int)(n - 1u) : 0;
    for (i = 0; i < n; i++) {
        memcpy_thunk(req, req_in, 40u);
        nu_invoke_cb_16aa0(ptrs[idx], (unsigned int)req);
        idx += reverse ? -1 : 1;
    }
}

/* 0x00007E7C: pop one byte from ring buffer under rtos_protect. */
int sub_00007E7C(unsigned int *rb, unsigned char *out)
{
    int rc = -51;

    rtos_protect(rb);
    if ((int)rb[6] > 0) {
        const unsigned char *buf = (const unsigned char *)rb[2];
        unsigned int head = rb[4];
        *out = buf[head];
        rb[4] = (head + 1u) % rb[3];
        rb[6]--;
        rc = 0;
    }
    rtos_unprotect();
    return rc;
}

/* 0x00007EDC: push one byte into ring buffer under rtos_protect. */
int sub_00007EDC(unsigned int *rb, unsigned char byte)
{
    int rc = -51;

    rtos_protect(rb);
    if (rb[6] < rb[3]) {
        unsigned char *buf = (unsigned char *)rb[2];
        unsigned int tail = rb[5];
        buf[tail] = byte;
        rb[5] = (tail + 1u) % rb[3];
        rb[6]++;
        rc = 0;
    }
    rtos_unprotect();
    return rc;
}

/* 0x0000992C: clean-room semaphore control block init and list registration. */
int sub_0000992C(unsigned char *sem, const char *name, unsigned int init_count, int suspend_type)
{
    unsigned int i;

    rtos_check_stack();
    *(unsigned int *)(sem + 12) = 0u;
    for (i = 0; i < 8u; i++)
        sem[16u + i] = (unsigned char)name[i];
    sem[28] = (suspend_type == 6) ? 1u : 0u;
    *(unsigned int *)(sem + 24) = init_count;
    *(unsigned int *)(sem + 36) = 0u;
    *(unsigned int *)(sem + 32) = 0u;
    *(unsigned int *)(sem + 0) = 0u;
    *(unsigned int *)(sem + 4) = 0u;
    rtos_protect(&g_nu_f714);
    *(unsigned int *)(sem + 12) = 0x53454D41u;
    CSC_Place_On_List((struct NuNode **)&g_nu_f710, (struct NuNode *)sem);
    g_nu_f71c++;
    rtos_unprotect();
    return 0;
}

/* 0x0000A9C0: reset HISR activation count and schedule next ready HISR if needed. */
void sub_0000A9C0(unsigned char *hisr)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    if (hisr[24] == 0u && hisr[27] != 0u) {
        unsigned int next = *(const unsigned int *)(hisr + 72);
        if ((unsigned int)hisr != next || hisr[26] != (unsigned char)g_nu_fc4c) {
            unsigned int *slot = *(unsigned int **)(hisr + 80);
            *slot = next;
            rtos_set_cur_hisr((void *)g_nu_f794[g_nu_fc4c]);
        }
    }
    *(unsigned int *)(hisr + 32) = *(const unsigned int *)(hisr + 64);
    rtos_unprotect();
}

/* 0x0000B518: clean-room HISR control block init and list registration. */
int sub_0000B518(unsigned char *hisr, const char *name, unsigned int entry,
                 unsigned int prio, unsigned int stack_addr, unsigned int stack_size)
{
    unsigned int i;

    rtos_check_stack();
    *(unsigned int *)(hisr + 12) = 0u;
    for (i = 0; i < 8u; i++)
        hisr[16u + i] = (unsigned char)name[i];
    *(unsigned int *)(hisr + 68) = entry;
    *(unsigned int *)(hisr + 52) = stack_size;
    *(unsigned int *)(hisr + 36) = stack_addr;
    hisr[26] = (unsigned char)(prio & 3u);
    *(unsigned int *)(hisr + 28) = 0u;
    *(unsigned int *)(hisr + 64) = 0u;
    *(unsigned int *)(hisr + 32) = 0u;
    *(unsigned int *)(hisr + 40) = 0u;
    *(unsigned int *)(hisr + 48) = stack_size;
    *(unsigned int *)(hisr + 0) = 0u;
    *(unsigned int *)(hisr + 4) = 0u;
    *(unsigned int *)(hisr + 60) = 0u;
    *(unsigned int *)(hisr + 56) = 0u;
    rtos_build_hisr_frame(hisr);
    rtos_protect(&g_nu_f788);
    *(unsigned int *)(hisr + 12) = 0x48495352u;
    CSC_Place_On_List((struct NuNode **)&g_nu_fb94, (struct NuNode *)hisr);
    g_nu_f778++;
    rtos_unprotect();
    return 0;
}

/* 0x00016C0C: clean-room I/O driver control block init and list registration. */
int sub_00016C0C(unsigned char *drv, const char *name, unsigned int assign_fn)
{
    unsigned int i;

    rtos_check_stack();
    *(unsigned int *)(drv + 32) = 0u;
    for (i = 0; i < 8u; i++)
        drv[20u + i] = (unsigned char)name[i];
    *(unsigned int *)(drv + 36) = assign_fn;
    rtos_protect(&g_nu_fcb8);
    *(unsigned int *)(drv + 32) = 0x494F4452u;
    CSC_Place_On_List((struct NuNode **)&g_nu_fcc4, (struct NuNode *)drv);
    g_nu_fcc0++;
    rtos_unprotect();
    return 0;
}

/* 0x000171F0: return pointer to Nucleus PLUS v1.15 copyright banner in ROM. */
const char *nucleus_banner_ref(void)
{
    return (const char *)0x00022248u;
}

/* 0x00017240: unlink timer node from active delta list g_nu_fd50. */
void sub_00017240(unsigned int *tmr)
{
    unsigned int *next = (unsigned int *)tmr[3];
    unsigned int *head = (unsigned int *)g_nu_fd50;

    if (next != head) {
        next[1] += tmr[1];
        head = next;
    }
    if (tmr == head) {
        g_nu_fd50 = 0u;
        rtos_expire_timer(tmr);
    } else {
        unsigned int *prev = (unsigned int *)tmr[4];
        prev[3] = (unsigned int)head;
        next[4] = (unsigned int)prev;
        if ((unsigned int *)g_nu_fd50 == tmr)
            g_nu_fd50 = (unsigned int)next;
    }
    tmr[4] = 0u;
    tmr[3] = 0u;
}

/* 0x0000A840: clean-room LISR registration / unregistration. */
int sub_0000A840(int vec, unsigned int handler, unsigned int *old_out)
{
    int rc = 0;

    rtos_check_stack();
    if (vec > 32)
        return -27;
    rtos_protect(&g_nu_fc54);
    if (handler != 0u) {
        unsigned char slot = g_nu_fc20[vec];
        if (slot != 0u) {
            *old_out = g_nu_fb9c[slot];
            g_nu_fc20[vec] = slot;
            g_nu_fb9c[slot] = handler;
        } else {
            unsigned int i;
            for (i = 1u; i < 33u; i++) {
                if (g_nu_fb9c[i] == 0u)
                    break;
            }
            if (i == 33u) {
                rc = -33;
            } else {
                g_nu_fc20[vec] = (unsigned char)i;
                g_nu_fb9c[i] = handler;
                *old_out = 0u;
                if (!startup_get_boot_flag())
                    vic_set_handler(vec, vic_get_handler(vec));
            }
        }
    } else {
        unsigned char slot = g_nu_fc20[vec];
        if (slot != 0u) {
            g_nu_fc20[vec] = 0u;
            *old_out = g_nu_fb9c[slot];
            g_nu_fb9c[slot] = 0u;
        } else {
            rc = -37;
        }
    }
    rtos_unprotect();
    return rc;
}

/* 0x000113E8: handle driver-level ioctl commands (1, 2, 3, 110, 111, 120, 121). */
void sub_000113E8(unsigned int *drv, unsigned int *req)
{
    unsigned int *ctx;
    unsigned int cmd;

    if (!req)
        return;
    if (!drv || !(ctx = (unsigned int *)drv[7])) {
        req[2] = (unsigned int)-4;
        return;
    }
    cmd = req[0];
    req[2] = (unsigned int)-51;
    switch (cmd) {
    case 1u:
        if (ctx[0x74 / 4])
            ctx[0x80 / 4] = (unsigned int)drv;
        break;
    case 2u:
        ctx[0x10 / 4] = 0u;
        req[2] = 0u;
        break;
    case 3u:
        ctx[0x10 / 4] = 1u;
        req[2] = 0u;
        break;
    case 110u:
        req[2] = 0u;
        ctx[0x50 / 4] = 0u;
        break;
    case 111u:
        req[2] = 0u;
        ctx[0x50 / 4] = 1u;
        break;
    case 120u:
        if (ctx[0x84 / 4]) {
            const unsigned int *buf = (const unsigned int *)ctx[0x84 / 4];
            unsigned int b0 = buf[0xFF0 / 4] & 0xFFu;
            unsigned int b1 = buf[0xFF4 / 4] & 0xFFu;
            unsigned int b2 = buf[0xFF8 / 4] & 0xFFu;
            unsigned int b3 = buf[0xFFC / 4];
            req[3] = (b3 << 24) | (b2 << 16) | (b1 << 8) | b0;
            req[2] = 0u;
        }
        break;
    case 121u:
        if (ctx[0x84 / 4]) {
            const unsigned int *buf = (const unsigned int *)ctx[0x84 / 4];
            unsigned int b0 = buf[0xFE0 / 4] & 0xFFu;
            unsigned int b1 = buf[0xFE4 / 4] & 0xFFu;
            unsigned int b2 = buf[0xFE8 / 4] & 0xFFu;
            unsigned int b3 = buf[0xFEC / 4];
            req[3] = (b3 << 24) | (b2 << 16) | (b1 << 8) | b0;
            req[2] = 0u;
        }
        break;
    default:
        break;
    }
    if ((req[0] == 1u ? (ctx[0x0C / 4] == 0u) : (ctx[0x0C / 4] != 0u)) &&
        ctx[0x70 / 4] != 0u && req[2] != 0u) {
        ((void (*)(unsigned int *, unsigned int *))ctx[0x70 / 4])(drv, req);
    }
}

/* 0x0001EEF0: zero-initialize Nucleus task/HISR/LISR scheduler globals. */
void sub_0001EEF0(void)
{
    unsigned int i;

    g_nu_f790 = 0u;
    g_nu_fc60 = 0u;
    for (i = 0; i < 256u; i++)
        g_nu_f794[i] = 0u;
    g_nu_fc5c = 0u;
    for (i = 0; i < 32u; i++)
        g_nu_f74c[i] = 0u;
    g_nu_fc4c = 256u;
    g_nu_fc50 = 0u;
    g_nu_f748 = 0u;
    g_nu_cur_thread = 0u;
    g_nu_fb94 = 0u;
    g_nu_f778 = 0u;
    for (i = 0; i < 3u; i++) {
        g_nu_f730[i] = 0u;
        g_nu_f73c[i] = 0u;
    }
    for (i = 0; i < 33u; i++) {
        g_nu_fc20[i] = 0u;
        g_nu_fb9c[i] = 0u;
    }
    g_nu_fc64 = 0u;
    g_nu_fc48 = 0u;
    g_nu_f76c = 0u;
    g_nu_f770 = 0u;
    g_nu_f77c = 0u;
    g_nu_fc54 = 0u;
    g_nu_f788 = 0u;
}

/* 0x0001695C: create DMA_HISR, register DMA LISR on IRQ 3, and unmask controller. */
int dma_hisr_init(void)
{
    unsigned int old;
    int rc;

    rc = sub_0000B518((unsigned char *)g_dma_hisr_obj, "DMA_HISR", (unsigned int)dma_irq_dispatch,
                      1u, (unsigned int)g_dma_hisr_stack_eedc, 2048u);
    if (rc != 0)
        return rc;
    rc = sub_0000A840((int)vic_get_irq_bit(3), (unsigned int)dma_hisr_trigger, &old);
    if (rc != 0)
        return rc;
    vic_select_irq(3);
    vic_enable_irq(3);
    *(volatile unsigned int *)0xBC000024u = 1u;
    return 0;
}

/* 0x00017B80: initialize NCS allocator handle and create NCS_SEM1..3 once. */
int sub_00017B80(unsigned int alloc_handle)
{
    int rc;

    if (g_ncs_init_f6e0 == 1u)
        return 0;
    if (alloc_handle == 0u)
        return -5251;
    g_ncs_fe40 = alloc_handle;
    rc = sub_0000992C(g_ncs_sem1_fdf0, "NCS_SEM1", 1u, 6);
    if (rc == 0) {
        rc = sub_0000992C(g_ncs_sem2_fe18, "NCS_SEM2", 1u, 6);
        if (rc == 0)
            rc = sub_0000992C(g_ncs_sem3_fdc8, "NCS_SEM3", 1u, 6);
    }
    g_ncs_init_f6e0 = 1u;
    return rc;
}

/* 0x0001A890: allocate and create an "SSL" semaphore with initial count. */
void *sub_0001A890(unsigned int init_count)
{
    unsigned char *sem = (unsigned char *)nu_alloc_17af0(40u);

    if (!sem)
        return 0;
    memset(sem, 0, 40u);
    if (sub_0000992C(sem, "SSL", init_count, 6) == 0)
        return sem;
    return 0;
}

/* 0x0001C840: allocate and zero 704-byte NCS context with refcount=1 at +0x284. */
void *sub_0001C840(void)
{
    void *p = 0;

    if (((int (*)(unsigned int, void **, unsigned int))0x0000A360u)(g_ncs_fe40, &p, 704u) == 0) {
        zero_704_bytes(p);
        *(unsigned int *)((unsigned char *)p + 644) = 1u;
    }
    return p;
}

/* 0x0001D93C: allocate and zero 72-byte NCS context with refcount=1 at +0x40. */
void *sub_0001D93C(void)
{
    void *p = 0;

    if (((int (*)(unsigned int, void **, unsigned int))0x0000A360u)(g_ncs_fe40, &p, 72u) == 0) {
        zero_3x20_1d700(p);
        *(unsigned int *)((unsigned char *)p + 64) = 1u;
    }
    return p;
}

extern unsigned int g_nu_f77c;
extern unsigned int g_nu_f784;
extern unsigned int g_nu_fc68;
extern unsigned int g_nu_fcb4;
extern unsigned int g_nu_fd68;
extern unsigned int g_nu_fcd8;
extern unsigned int g_nu_fd54;
extern void zero_u32_array(void *p, unsigned int count);
extern void nu_init_16d2c(void);
extern void nu_init_16d58(void);
extern void nu_init_16d84(void);
extern void nu_init_17198(void);
extern void nu_init_171c4(void);
extern void nu_init_171fc(void);
extern void nu_init_179e0(void);
extern void nu_init_17a0c(void);
extern void nu_init_17a20(void);
extern void nu_init_17a4c(void);
extern unsigned int rtos_get_active_timer(void);
extern void rtos_schedule(void);

/* 0x0000A970: dispatch IRQ vector handler or call default handler 0x00009814. */
void sub_0000A970(unsigned int irq)
{
    unsigned char idx = g_nu_fc20[irq];

    if (idx != 0u) {
        ((void (*)(void))g_nu_fb9c[idx])();
        return;
    }
    g_nu_f784 = irq;
    if (irq != 0u)
        ((void (*)(unsigned int))0x00009814u)(4u);
}

/* 0x0000AEB0: clean up current thread callback and suspend with status 11. */
void sub_0000AEB0(void)
{
    unsigned int *cur = (unsigned int *)g_nu_fc50;

    ((void (*)(unsigned int, unsigned int))cur[92 / 4])(cur[96 / 4], cur[100 / 4]);
    rtos_protect(&g_nu_f77c);
    ((void (*)(unsigned int, unsigned int, unsigned int, unsigned int, int))0x0000AC8Cu)(
        g_nu_fc50, 11u, 0u, 0u, -1);
}

/* 0x000112DC: allocate count u32 words from pool g_nu_fc68 and zero them. */
void *sub_000112DC(unsigned int count, unsigned int timeout)
{
    void *p = 0;

    if (((int (*)(void *, void **, unsigned int, unsigned int))0x000176D8u)(
            &g_nu_fc68, &p, count << 2, timeout) != 0)
        return 0;
    zero_u32_array(p, count);
    return p;
}

/* 0x00016A3C: run Nucleus subsystem initialization sequence and enter scheduler. */
void sub_00016A3C(unsigned int arg)
{
    g_nu_fcb4 = 1u;
    nucleus_banner_ref();
    nu_init_17a0c();
    nu_init_17a4c();
    sub_0001EEF0();
    nu_init_16d58();
    nu_init_171c4();
    nu_init_16d84();
    nu_init_171fc();
    nu_init_17a20();
    nu_init_17198();
    nu_init_179e0();
    ((void (*)(void))0x000175D4u)();
    nu_init_16d2c();
    ((void (*)(unsigned int))0x000096D0u)(arg);
    g_nu_fcb4 = 2u;
    rtos_schedule();
}

/* 0x00017570: check timer expiration state and trigger HISR sub_0000A9C0. */
void sub_00017570(void)
{
    unsigned int hisr;

    if (g_nu_fd68 == 2u)
        ((void (*)(void))0x00017430u)();
    hisr = rtos_get_active_timer();
    if (hisr != 0u) {
        g_nu_fcd8 = 1u;
        sub_0000A9C0((unsigned char *)hisr);
        g_nu_fd54 = 0u;
    }
}
