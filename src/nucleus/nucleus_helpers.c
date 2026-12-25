/* CFLAGS: -O2 -fno-tree-ter */
/* Clean-room Nucleus PLUS C helpers reconstructed from disassembly. */

#include "nucleus.h"

extern void vic_disable_irq(int idx);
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
extern const char *nucleus_banner_ref(void);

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
extern int sub_0000A360(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int suspend);
extern int sub_000176D8(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend);
extern void sub_000175D4(void);
extern int sub_000096D0(unsigned int arg);
extern void sub_00017430(void);
extern void sub_00009814(int code);

void *sub_0001C840(void)
{
    void *p = 0;

    if (sub_0000A360((unsigned int *)g_ncs_fe40, (unsigned int *)&p, 704u, 0u) == 0) {
        zero_704_bytes(p);
        *(unsigned int *)((unsigned char *)p + 644) = 1u;
    }
    return p;
}

/* 0x0001D93C: allocate and zero 72-byte NCS context with refcount=1 at +0x40. */
void *sub_0001D93C(void)
{
    void *p = 0;

    if (sub_0000A360((unsigned int *)g_ncs_fe40, (unsigned int *)&p, 72u, 0u) == 0) {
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
        sub_00009814(4);
}

/* 0x0000AEB0: clean up current thread callback and suspend with status 11. */
void sub_0000AEB0(void)
{
    unsigned int *cur = (unsigned int *)g_nu_fc50;

    ((void (*)(unsigned int, unsigned int))cur[92 / 4])(cur[96 / 4], cur[100 / 4]);
    rtos_protect(&g_nu_f77c);
    sub_0000AC8C((void *)g_nu_fc50, 11u, 0u, 0u, (unsigned int)-1);
}

/* 0x000112DC: allocate count u32 words from pool g_nu_fc68 and zero them. */
void *sub_000112DC(unsigned int count, unsigned int timeout)
{
    void *p = 0;

    if (sub_000176D8(&g_nu_fc68, (unsigned int *)&p, count << 2, 0u, timeout) != 0)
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
    sub_000175D4();
    nu_init_16d2c();
    sub_000096D0(arg);
    g_nu_fcb4 = 2u;
    rtos_schedule();
}

/* 0x00017570: check timer expiration state and trigger HISR sub_0000A9C0. */
void sub_00017570(void)
{
    unsigned int hisr;

    if (g_nu_fd68 == 2u)
        sub_00017430();
    hisr = rtos_get_active_timer();
    if (hisr == 0u)
        return;
    g_nu_fcd8 = 1u;
    sub_0000A9C0((unsigned char *)hisr);
    g_nu_fd54 = 0u;
}

extern unsigned int sub_000097A4(unsigned int val);
extern unsigned int sub_000097DC(unsigned int val);
extern void sub_0000977C(void);
extern void sub_00009814(int code);
extern int sub_0000B608(void *tcb, const char *name, void (*entry)(void),
                        unsigned int argc, void *argv, void *stack,
                        unsigned int stack_size, unsigned int prio,
                        unsigned int slice, unsigned int preempt, unsigned int auto_start);
extern int sub_0000AF94(void *task, unsigned int reason);
extern void rtos_relinquish(void);
extern void rtos_release_protect(void *p);
extern void rtos_set_protect_ptr(void *p);
extern unsigned int g_nu_f77c;
extern void *rtos_get_cur_thread(void);

/* 0x000096D0: record start tick and arg, configure fatal hooks, create Main task. */
int sub_000096D0(unsigned int arg)
{
    unsigned int tick = rtos_get_clock();
    unsigned char *base = (unsigned char *)&g_nu_tick_start;
    int r;

    *(unsigned int *)(base + 0x20ACu) = arg;
    *(unsigned int *)(base + 0u) = tick;
    sub_000097A4(0x00009684u);
    sub_000097DC(1u);
    r = sub_0000B608(base + 4u, "Main", sub_0000977C, 0u, 0,
                     base + 0xACu, 0x2000u, 20u, 5u, 10u, 12u);
    if (r != 0)
        sub_00009814(r);
    return r;
}

/* 0x0000B158: expire task/timer notification and resume waiting task. */
void sub_0000B158(unsigned char *task)
{
    void *prot;
    unsigned int state;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    prot = *(void **)(task + 112);
    state = task[90] ? task[89] : task[24];
    rtos_unprotect();
    if (prot)
        rtos_protect(prot);
    rtos_protect(&g_nu_f77c);
    if ((task[24] == state || (task[90] && task[89] == state))
        && *(unsigned int *)(task + 116) != 0u
        && *(unsigned int *)(task + 124) == 0u) {
        void (*cb)(unsigned int) = *(void (**)(unsigned int))(task + 104);
        *(unsigned int *)(task + 116) = 0u;
        if (cb)
            cb(*(unsigned int *)(task + 108));
        sub_0000AF94(task, state);
    }
    if (prot) {
        rtos_set_protect_ptr(prot);
        rtos_release_protect(&g_nu_f77c);
    }
    rtos_unprotect();
}

/* 0x00016AC8: release active protection and suspend current task with reason 10. */
int sub_00016AC8(unsigned int a0, unsigned int a1, unsigned int a2)
{
    void *prot;
    void *cur;

    rtos_check_stack();
    prot = *(void **)((unsigned char *)g_nu_cur_thread + 56u);
    rtos_protect(&g_nu_f77c);
    if (prot) {
        rtos_release_protect(prot);
        *(void **)((unsigned char *)g_nu_cur_thread + 112u) = prot;
    }
    cur = rtos_get_cur_thread();
    sub_0000AC8C(cur, 10u, a0, a1, a2);
    return 0;
}

/* 0x00016DE0: deallocate block to dynamic memory pool and wake first waiter. */
int sub_00016DE0(void *ptr)
{
    unsigned int *hdr = (unsigned int *)((unsigned char *)ptr - 8u);
    unsigned int *pool;

    rtos_check_stack();
    pool = (unsigned int *)hdr[1];
    rtos_protect(&g_nu_f77c);
    if (pool[13] != 0u) {
        unsigned int *wait = (unsigned int *)pool[14];
        pool[13]--;
        CSC_Remove_From_List((struct NuNode **)&pool[14], (struct NuNode *)wait);
        wait[6] = 0u;
        wait[5] = (unsigned int)ptr;
        if (sub_0000AF94((void *)wait[4], 8u) != 0)
            rtos_relinquish();
    } else {
        pool[9]++;
        pool[10]--;
        hdr[0] = pool[11];
        pool[11] = (unsigned int)hdr;
    }
    rtos_unprotect();
    return 0;
}

extern unsigned int g_nu_fd48;
extern unsigned int g_nu_fd50;
extern unsigned int g_nu_fcec;
extern void rtos_start_timer(unsigned int ticks);
extern int sub_000172D4(unsigned int *tmr, unsigned int time);

/* 0x00016FB8: allocate block from dynamic memory pool, optionally suspending. */
int sub_00016FB8(unsigned char *pool, void **out, int suspend)
{
    unsigned int avail;
    int status;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    avail = *(unsigned int *)(pool + 36);
    if (avail != 0u) {
        unsigned int *blk = *(unsigned int **)(pool + 44);
        *(unsigned int *)(pool + 36) = avail - 1u;
        *(unsigned int *)(pool + 40) = *(unsigned int *)(pool + 40) + 1u;
        *(unsigned int *)(pool + 44) = blk[0];
        blk[0] = 0u;
        *out = blk + 2;
        status = 0;
    } else if (suspend != 0) {
        unsigned int wait_rec[7];
        void *cur;
        *(unsigned int *)(pool + 52) = *(unsigned int *)(pool + 52) + 1u;
        wait_rec[0] = 0u;
        wait_rec[1] = 0u;
        wait_rec[3] = (unsigned int)pool;
        cur = rtos_get_cur_thread();
        wait_rec[4] = (unsigned int)cur;
        if (pool[48] != 0u) {
            CSC_Place_On_List((struct NuNode **)(pool + 56), (struct NuNode *)wait_rec);
        } else {
            ((unsigned char *)wait_rec)[8] = ((unsigned char *)cur)[26];
            CSC_Priority_Place_On_List((struct NuNode **)(pool + 56), (struct NuNode *)wait_rec);
        }
        sub_0000AC8C(cur, 8u, 0x00016DB0u, (unsigned int)wait_rec, (unsigned int)suspend);
        status = (int)wait_rec[6];
        *out = (void *)wait_rec[5];
    } else {
        status = -34;
    }
    rtos_unprotect();
    return status;
}

/* 0x00017430: process expired software timers and reschedule next tick. */
void sub_00017430(void)
{
    unsigned int *head;

    rtos_protect(&g_nu_f77c);
    rtos_expire_timer(0);
    g_nu_fd48 = 1u;
    if (g_nu_fd50 != 0u) {
        unsigned int *t = (unsigned int *)g_nu_fd50;
        if (t[1] <= g_nu_fcec)
            t[1] = 0u;
        else
            t[1] -= g_nu_fcec;
    }
    rtos_unprotect();
    for (;;) {
        rtos_protect(&g_nu_f77c);
        head = (unsigned int *)g_nu_fd50;
        if (!head || head[1] != 0u)
            break;
        if (head[0] == 1u) {
            unsigned char *tmr = (unsigned char *)head[2];
            void (*cb)(unsigned int) = *(void (**)(unsigned int))(tmr + 24);
            unsigned int arg = *(unsigned int *)(tmr + 28);
            unsigned int resched = *(unsigned int *)(tmr + 44);
            tmr[32] = 0u;
            *(unsigned int *)(tmr + 36) = *(unsigned int *)(tmr + 36) + 1u;
            sub_00017240(head);
            if (resched != 0u) {
                tmr[32] = 1u;
                sub_000172D4(head, resched);
            }
            rtos_unprotect();
            cb(arg);
        } else {
            void *task = (void *)head[2];
            sub_00017240(head);
            rtos_unprotect();
            sub_0000B158((unsigned char *)task);
        }
    }
    rtos_unprotect();
    rtos_protect(&g_nu_f77c);
    g_nu_fd48 = 0u;
    if (g_nu_fd50 != 0u) {
        g_nu_fcec = ((unsigned int *)g_nu_fd50)[1];
        rtos_start_timer(g_nu_fcec);
    }
    rtos_unprotect();
}

extern unsigned int g_nu_f720;
extern unsigned int g_nu_f724;
extern unsigned int g_nu_f728;
extern unsigned int g_nu_fd68;
extern unsigned int rtos_get_timer_val(void);
extern void rtos_update_timer_min(unsigned int val);

/* 0x0000A214: initialize dynamic memory pool control block and first free block. */
int sub_0000A214(unsigned char *pool, const unsigned char *name, unsigned int *mem,
                 unsigned int size, unsigned int min_alloc, unsigned char suspend_type)
{
    unsigned int aligned_min = min_alloc > 27u ? ((min_alloc + 3u) & ~3u) : 28u;
    unsigned int aligned_size = size & ~3u;
    unsigned int avail = aligned_size - 40u;
    unsigned int *tail;
    int i;

    rtos_check_stack();
    *(unsigned int *)(pool + 20) = 0u;
    for (i = 0; i < 8; i++)
        pool[24 + i] = name[i];
    *(unsigned int *)(pool + 36) = aligned_size;
    pool[56] = (suspend_type == 6u) ? 1u : 0u;
    *(unsigned int *)(pool + 44) = avail;
    *(unsigned int *)(pool + 40) = aligned_min;
    *(unsigned int *)(pool + 32) = (unsigned int)mem;
    *(unsigned int *)(pool + 64) = 0u;
    *(unsigned int *)(pool + 60) = 0u;
    *(unsigned int *)(pool + 0) = 0u;
    *(unsigned int *)(pool + 4) = 0u;
    *(unsigned int *)(pool + 48) = (unsigned int)mem;
    *(unsigned int *)(pool + 52) = (unsigned int)mem;
    mem[2] = 1u;
    mem[3] = (unsigned int)pool;
    tail = (unsigned int *)((unsigned char *)mem + avail + 16u);
    mem[0] = (unsigned int)tail;
    mem[1] = (unsigned int)tail;
    mem[4] = (unsigned int)tail;
    mem[5] = (unsigned int)tail;
    tail[0] = (unsigned int)mem;
    tail[1] = (unsigned int)mem;
    tail[2] = 0u;
    tail[3] = (unsigned int)pool;
    tail[4] = (unsigned int)mem;
    tail[5] = (unsigned int)mem;
    *(unsigned int *)(pool + 12) = 0u;
    rtos_protect(&g_nu_f728);
    *(unsigned int *)(pool + 20) = 0x44594E41u;
    CSC_Place_On_List((struct NuNode **)&g_nu_f724, (struct NuNode *)pool);
    g_nu_f720++;
    rtos_unprotect();
    return 0;
}

/* 0x0000B29C: terminate a task control block and remove any active timer. */
int sub_0000B29C(unsigned char *task)
{
    rtos_check_stack();
    if (task == (unsigned char *)g_nu_cur_thread) {
        rtos_protect(&g_nu_f77c);
        sub_0000AC8C(task, 12u, 0u, 0u, (unsigned int)-1);
        return 0;
    }
    rtos_protect(&g_nu_f77c);
    while ((unsigned int)(task[24] - 11u) > 1u) {
        void *prot;
        unsigned int st = task[24];
        if (st == 0u) {
            sub_0000AC8C(task, 12u, 0u, 0u, (unsigned int)-1);
            rtos_unprotect();
            rtos_protect(&g_nu_f77c);
            continue;
        }
        prot = *(void **)(task + 112);
        rtos_unprotect();
        if (prot)
            rtos_protect(prot);
        rtos_protect(&g_nu_f77c);
        if (task[24] == st && *(void **)(task + 112) == prot) {
            void (*cb)(unsigned int) = *(void (**)(unsigned int))(task + 104);
            if (cb)
                cb(*(unsigned int *)(task + 108));
            task[24] = 12u;
            if (*(unsigned int *)(task + 116) != 0u) {
                nu_call_17240_if_linked(task + 120);
                *(unsigned int *)(task + 116) = 0u;
            }
        }
        if (prot) {
            rtos_release_protect(prot);
            *(void **)(task + 112) = 0;
        }
        rtos_unprotect();
        rtos_protect(&g_nu_f77c);
    }
    rtos_unprotect();
    return 0;
}

/* 0x000172D4: insert software timer node into delta list and arm hardware timer. */
int sub_000172D4(unsigned int *node, unsigned int time)
{
    unsigned int *cur = (unsigned int *)g_nu_fd50;
    unsigned int rem;

    if (!cur) {
        node[3] = (unsigned int)node;
        node[4] = (unsigned int)node;
        g_nu_fd50 = (unsigned int)node;
        g_nu_fcec = time;
        node[1] = time;
        if (time != 0u)
            rtos_start_timer(g_nu_fcec);
        else
            g_nu_fd68 = 2u;
        return 0;
    }
    if (g_nu_fd48 != 0u) {
        rem = cur[1];
    } else {
        unsigned int elapsed = g_nu_fcec - rtos_get_timer_val();
        g_nu_fcec -= elapsed;
        if (elapsed >= cur[1]) {
            rem = 0u;
            cur[1] = 0u;
        } else {
            rem = cur[1] - elapsed;
            cur[1] = rem;
        }
    }
    while (time >= rem) {
        cur = (unsigned int *)cur[3];
        time -= rem;
        if (cur == (unsigned int *)g_nu_fd50)
            goto insert;
        rem = cur[1];
    }
    cur[1] = rem - time;
    if (cur == (unsigned int *)g_nu_fd50)
        g_nu_fd50 = (unsigned int)node;
insert:
    node[3] = (unsigned int)cur;
    node[4] = cur[4];
    node[1] = time;
    ((unsigned int *)cur[4])[3] = (unsigned int)node;
    cur[4] = (unsigned int)node;
    if (g_nu_fd48 == 0u && ((unsigned int *)g_nu_fd50)[1] <= g_nu_fcec) {
        g_nu_fcec = ((unsigned int *)g_nu_fd50)[1];
        if (g_nu_fcec != 0u)
            rtos_update_timer_min(g_nu_fcec);
        else
            g_nu_fd68 = 2u;
    }
    return 0;
}

extern unsigned char g_nu_prio_lut_8168[];
extern void rtos_build_task_frame(void *task);
extern void rtos_force_protect(void *task);
extern void thunk_172d4(void *tmr, int timeout);

/* 0x0000AC8C: suspend task control block with reason, cleanup callback, and optional timeout. */
void sub_0000AC8C(void *task_p, unsigned int reason, unsigned int cleanup, unsigned int info, unsigned int ticks)
{
    unsigned char *task = (unsigned char *)task_p;

    rtos_check_stack();
    if (ticks != (unsigned int)-1) {
        *(unsigned int *)(task + 116) = 1u;
        thunk_172d4(task + 120, (int)ticks);
    }
    while (task != (unsigned char *)g_nu_cur_thread && *(unsigned int *)(task + 56) != 0u) {
        rtos_unprotect();
        rtos_force_protect(task);
        rtos_protect(&g_nu_f77c);
    }
    if (task[24] != 0u) {
        if (reason == 1u)
            task[25] = 1u;
        return;
    }
    task[24] = (unsigned char)reason;
    *(unsigned int *)(task + 104) = cleanup;
    *(unsigned int *)(task + 108) = info;
    {
        unsigned char **head_pp = *(unsigned char ***)(task + 80);
        unsigned char *next = *(unsigned char **)(task + 72);
        if (task == next) {
            *(unsigned char **)(task + 68) = 0;
            *(unsigned char **)(task + 72) = 0;
            *head_pp = 0;
            **(unsigned char **)(task + 84) &= (unsigned char)(~task[88]);
            if (**(unsigned char **)(task + 84) == 0u)
                g_nu_fc5c &= ~(*(unsigned int *)(task + 76));
            if (task[26] == (unsigned char)g_nu_fc4c) {
                if (g_nu_fc5c != 0u) {
                    int shift;
                    unsigned int idx;
                    if (g_nu_fc5c & 0xFFu) shift = 0;
                    else if (g_nu_fc5c & 0xFF00u) shift = 8;
                    else if (g_nu_fc5c & 0xFF0000u) shift = 16;
                    else shift = 24;
                    idx = (unsigned int)g_nu_prio_lut_8168[(unsigned char)(g_nu_fc5c >> shift)] + (unsigned int)shift;
                    g_nu_fc4c = (unsigned int)g_nu_prio_lut_8168[g_nu_f74c[idx]] + 8u * idx;
                } else {
                    g_nu_fc4c = 256u;
                }
            }
        } else {
            unsigned char *prev = *(unsigned char **)(task + 68);
            *(unsigned char **)(prev + 72) = next;
            *(unsigned char **)(next + 68) = prev;
            if (task == *head_pp)
                *head_pp = next;
            *(unsigned char **)(task + 68) = 0;
            *(unsigned char **)(task + 72) = 0;
        }
    }
    if (task == (unsigned char *)g_nu_fc50) {
        if (g_nu_fc4c > 255u)
            rtos_set_cur_hisr(0);
        else
            rtos_set_cur_hisr((void *)g_nu_f794[g_nu_fc4c]);
    }
    if (task == (unsigned char *)g_nu_cur_thread)
        rtos_relinquish();
}

/* 0x0000AF94: resume a suspended task control block and return whether preemption is needed. */
int sub_0000AF94(void *task_p, unsigned int reason)
{
    unsigned char *task = (unsigned char *)task_p;

    rtos_check_stack();
    if (task[24] != (unsigned char)reason) {
        if (reason == 1u)
            task[25] = 0u;
        if (task[89] == (unsigned char)reason && task[90] != 0u) {
            task[89] = 0u;
            if (*(unsigned int *)(task + 116) != 0u) {
                nu_call_17240_if_linked(task + 120);
                *(unsigned int *)(task + 116) = 0u;
            }
        }
        return 0;
    }
    if (task[90] == 0u) {
        *(unsigned int *)(task + 112) = 0u;
        *(unsigned int *)(task + 104) = 0u;
        *(unsigned int *)(task + 108) = 0u;
    }
    if (*(unsigned int *)(task + 116) != 0u && task[90] == 0u) {
        nu_call_17240_if_linked(task + 120);
        *(unsigned int *)(task + 116) = 0u;
    }
    if (task[25] != 0u) {
        task[24] = 1u;
        task[25] = 0u;
        return 0;
    }
    {
        unsigned char **head_pp = *(unsigned char ***)(task + 80);
        unsigned char *head = *head_pp;
        task[24] = 0u;
        if (head) {
            unsigned char *tail = *(unsigned char **)(head + 68);
            *(unsigned char **)(tail + 72) = task;
            *(unsigned char **)(task + 68) = tail;
            *(unsigned char **)(task + 72) = head;
            *(unsigned char **)(head + 68) = task;
            return 0;
        }
        *(unsigned char **)(task + 68) = task;
        *(unsigned char **)(task + 72) = task;
        *head_pp = task;
        g_nu_fc5c |= *(unsigned int *)(task + 76);
        **(unsigned char **)(task + 84) |= task[88];
        if (task[26] >= g_nu_fc4c)
            return 0;
        g_nu_fc4c = task[26];
        if (g_nu_fc50 != 0u) {
            if (*(unsigned char *)(g_nu_fc50 + 27u) == 0u && g_nu_fcb4 != 1u)
                return 0;
            rtos_set_cur_hisr(task);
            if (g_nu_cur_thread == 0)
                return 0;
            return *(unsigned int *)((unsigned char *)g_nu_cur_thread + 12u) == 0x5441534Bu;
        }
        rtos_set_cur_hisr(task);
        return 0;
    }
}

/* 0x0000B608: create and optionally start a Nucleus task control block. */
int sub_0000B608(void *tcb_p, const char *name, void (*entry)(void),
                 unsigned int argc, void *argv, void *stack,
                 unsigned int stack_size, unsigned int prio,
                 unsigned int slice, unsigned int preempt, unsigned int auto_start)
{
    unsigned char *tcb = (unsigned char *)tcb_p;
    unsigned char p = (unsigned char)prio;
    int i;

    rtos_check_stack();
    *(unsigned int *)(tcb + 12) = 0u;
    for (i = 0; i < 8; i++)
        tcb[16 + i] = (unsigned char)name[i];
    *(void (**)(void))(tcb + 92) = entry;
    *(unsigned int *)(tcb + 96) = argc;
    *(void **)(tcb + 100) = argv;
    tcb[24] = 1u;
    *(unsigned int *)(tcb + 32) = slice;
    tcb[25] = 0u;
    *(unsigned int *)(tcb + 28) = 0u;
    *(unsigned int *)(tcb + 64) = slice;
    *(unsigned int *)(tcb + 56) = 0u;
    *(unsigned int *)(tcb + 112) = 0u;
    *(unsigned int *)(tcb + 104) = 0u;
    *(unsigned int *)(tcb + 108) = 0u;
    tcb[27] = ((unsigned char)preempt == 10u) ? 1u : 0u;
    *(void **)(tcb + 36) = stack;
    *(unsigned int *)(tcb + 76) = 1u << (p >> 3);
    *(unsigned char **)(tcb + 84) = &g_nu_f74c[p >> 3];
    *(unsigned int **)(tcb + 80) = &g_nu_f794[p];
    tcb[88] = (unsigned char)(1u << (p & 7u));
    *(unsigned int *)(tcb + 52) = stack_size;
    *(unsigned int *)(tcb + 40) = 0u;
    *(unsigned int *)(tcb + 48) = stack_size;
    tcb[26] = p;
    *(unsigned int *)(tcb + 0) = 0u;
    *(unsigned int *)(tcb + 4) = 0u;
    *(unsigned int *)(tcb + 68) = 0u;
    *(unsigned int *)(tcb + 72) = 0u;
    rtos_build_task_frame(tcb);
    *(unsigned int *)(tcb + 116) = 0u;
    *(unsigned int *)(tcb + 140) = 0u;
    *(unsigned int *)(tcb + 144) = 0u;
    *(unsigned int *)(tcb + 148) = 0u;
    tcb[90] = 0u;
    nu_list_node_init(tcb + 120, tcb);
    rtos_protect(&g_nu_f770);
    *(unsigned int *)(tcb + 12) = 0x5441534Bu;
    CSC_Place_On_List((struct NuNode **)&g_nu_f790, (struct NuNode *)tcb);
    g_nu_fc60++;
    rtos_unprotect();
    if ((unsigned char)auto_start == 12u) {
        rtos_protect(&g_nu_f77c);
        if (sub_0000AF94(tcb, 1u) != 0)
            rtos_relinquish();
        else
            rtos_unprotect();
    }
    return 0;
}



/* 0x000098B4: release Nucleus semaphore (SMCE_Release_Semaphore). */
int sub_000098B4(unsigned int *sem)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    if (sem[8] != 0u) {
        unsigned int *node = (unsigned int *)sem[9];

        sem[8]--;
        CSC_Remove_From_List((struct NuNode **)(sem + 9), (struct NuNode *)node);
        node[5] = 0u;
        if (sub_0000AF94((void *)node[4], 6u) != 0)
            rtos_relinquish();
    } else {
        sem[6]++;
    }
    rtos_unprotect();
    return 0;
}

/* 0x000099FC: obtain Nucleus semaphore (SMCE_Obtain_Semaphore). */
int sub_000099FC(unsigned int *sem, unsigned int suspend)
{
    int status;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    if (sem[6] != 0u) {
        sem[6]--;
        status = 0;
    } else if (suspend != 0u) {
        unsigned int node[6];
        unsigned char *task;

        node[0] = 0u;
        node[1] = 0u;
        sem[8]++;
        node[3] = (unsigned int)sem;
        task = (unsigned char *)rtos_get_cur_thread();
        node[4] = (unsigned int)task;
        if (((unsigned char *)sem)[28] != 0u) {
            CSC_Place_On_List((struct NuNode **)(sem + 9), (struct NuNode *)node);
        } else {
            ((unsigned char *)node)[8] = task[26];
            CSC_Priority_Place_On_List((struct NuNode **)(sem + 9), (struct NuNode *)node);
        }
        sub_0000AC8C(task, 6u, (unsigned int)nu_cleanup_wait_988c, (unsigned int)node, suspend);
        status = (int)node[5];
    } else {
        status = -51;
    }
    rtos_unprotect();
    return status;
}

/* 0x00009AD0: delete Nucleus semaphore (SMCE_Delete_Semaphore). */
int sub_00009AD0(unsigned int *sem)
{
    int preempt = 0;
    unsigned int *node;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    sem[3] = 0u;
    rtos_unprotect();
    rtos_protect(&g_nu_f714);
    CSC_Remove_From_List((struct NuNode **)&g_nu_f710, (struct NuNode *)sem);
    g_nu_f71c--;
    node = (unsigned int *)sem[9];
    if (node != 0) {
        while (node != 0) {
            rtos_protect(&g_nu_f77c);
            node[5] = (unsigned int)-48;
            preempt |= sub_0000AF94((void *)node[4], 6u);
            node = (unsigned int *)node[1];
            if ((unsigned int *)sem[9] == node)
                break;
            rtos_set_protect_ptr(&g_nu_f714);
            rtos_release_protect(&g_nu_f77c);
        }
        if ((unsigned int *)sem[9] == node) {
            rtos_set_protect_ptr(&g_nu_f714);
            rtos_release_protect(&g_nu_f77c);
        }
        if (preempt != 0)
            rtos_relinquish();
    }
    rtos_unprotect();
    return 0;
}

/* 0x000175D4: initialize Nucleus timer subsystem and create SYSTEM H HISR. */
extern unsigned int g_nu_fce0;
extern unsigned int g_nu_fce4;
extern unsigned int g_nu_fcf0[];
extern unsigned int g_nu_fcdc;
extern unsigned int g_nu_fd4c;
extern unsigned int g_nu_fd58;
extern unsigned char g_nu_fd5c;
extern unsigned int g_nu_fd60;
extern unsigned int g_nu_fd64;
extern unsigned int g_nu_fd6c;
extern void sub_00017570(void);
extern void sub_00009814(int code);

void sub_000175D4(void)
{
    g_nu_fce0 = 0u;
    g_nu_fd4c = 0u;
    g_nu_fd50 = 0u;
    g_nu_fd48 = 0u;
    g_nu_fd58 = 0u;
    g_nu_fcdc = 0u;
    g_nu_fd68 = 1u;
    g_nu_fd64 = 0u;
    g_nu_fd54 = 0u;
    g_nu_fcd8 = 1u;
    g_nu_fcf0[3] = 0u;
    g_nu_fce4 = 0u;
    if (sub_0000B518(g_nu_fcf0, "SYSTEM H", (unsigned int)sub_00017570, g_nu_fd5c, g_nu_fd60, g_nu_fd6c) != 0)
        sub_00009814(1);
}

/* 0x0000A360: allocate memory from Nucleus dynamic pool (DMCE_Allocate_Memory). */
int sub_0000A360(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int suspend)
{
    unsigned int req;
    unsigned int *start;
    unsigned int *cur;
    unsigned int avail = 0u;
    int status;

    rtos_check_stack();
    req = pool[10];
    if (req <= size)
        req = (size + 3u) & ~3u;
    rtos_protect(pool + 3);
    start = (unsigned int *)pool[13];
    cur = start;
    do {
        avail = cur[0] - (unsigned int)cur - 16u;
        if (req <= avail) {
            if (cur[2] != 0u)
                break;
            avail = 0u;
        }
        cur = (unsigned int *)cur[4];
    } while (cur != start);

    if (req <= avail) {
        unsigned int *next;

        if (pool[10] + 16u + req > avail) {
            next = (unsigned int *)cur[4];
            next[5] = cur[5];
            ((unsigned int *)cur[5])[4] = (unsigned int)next;
            pool[11] -= avail;
        } else {
            next = (unsigned int *)((unsigned char *)cur + req + 16u);
            next[4] = cur[4];
            next[5] = cur[5];
            ((unsigned int *)cur[4])[5] = (unsigned int)next;
            ((unsigned int *)cur[5])[4] = (unsigned int)next;
            next[0] = cur[0];
            next[1] = (unsigned int)cur;
            next[2] = 1u;
            ((unsigned int *)cur[0])[1] = (unsigned int)next;
            next[3] = (unsigned int)pool;
            cur[0] = (unsigned int)next;
            pool[11] -= (req + 16u);
        }
        if (cur == start)
            pool[13] = (unsigned int)next;
        cur[2] = 0u;
        *out = (unsigned int)(cur + 4);
        status = 0;
    } else if (suspend != 0u) {
        unsigned int node[8];
        unsigned char *task;

        pool[15]++;
        node[0] = 0u;
        node[1] = 0u;
        node[3] = (unsigned int)pool;
        node[4] = req;
        task = (unsigned char *)rtos_get_cur_thread();
        node[5] = (unsigned int)task;
        if (((unsigned char *)pool)[56] != 0u) {
            CSC_Place_On_List((struct NuNode **)(pool + 16), (struct NuNode *)node);
        } else {
            ((unsigned char *)node)[8] = task[26];
            CSC_Priority_Place_On_List((struct NuNode **)(pool + 16), (struct NuNode *)node);
        }
        rtos_protect(&g_nu_f77c);
        *((unsigned int *)((unsigned char *)g_nu_cur_thread + 112)) = (unsigned int)(pool + 3);
        rtos_release_protect(pool + 3);
        sub_0000AC8C(task, 9u, (unsigned int)nu_cleanup_wait_9e18, (unsigned int)node, suspend);
        status = (int)node[7];
        *out = node[6];
    } else {
        *out = 0u;
        status = -32;
    }
    rtos_unprotect();
    return status;
}

/* 0x00009E48: free block back to Nucleus dynamic memory pool (DMCE_Deallocate_Memory). */
int sub_00009E48(void *mem)
{
    unsigned int *hdr = (unsigned int *)((unsigned char *)mem - 16);
    unsigned int *pool;
    unsigned int *next;
    unsigned int *prev;
    unsigned int *prev_prev;
    unsigned int bsize;
    int coalesce;
    int preempt;
    unsigned int *waiter;

    rtos_check_stack();
    pool = (unsigned int *)hdr[3];
    rtos_protect(pool + 3);
    next = (unsigned int *)hdr[0];
    prev = (unsigned int *)next[1];
    if (prev != hdr || prev != *(unsigned int **)(prev[1])) {
        rtos_unprotect();
        return -15;
    }
    prev[2] = 1u;
    prev_prev = (unsigned int *)prev[1];
    coalesce = (next[2] != 0u) ? 2 : 0;
    if (prev_prev[2] != 0u)
        coalesce++;
    bsize = (unsigned int)next - (unsigned int)prev;
    if (coalesce == 1) {
        pool[11] += bsize;
        prev_prev[0] = prev[0];
        ((unsigned int *)prev[0])[1] = (unsigned int)prev_prev;
        pool[13] = (unsigned int)prev_prev;
    } else if (coalesce == 0) {
        unsigned int *head = (unsigned int *)pool[13];
        unsigned int *head_next = (unsigned int *)head[4];

        pool[11] = pool[11] - 16u + bsize;
        prev[5] = (unsigned int)head;
        prev[4] = (unsigned int)head_next;
        head_next[5] = (unsigned int)prev;
        head[4] = (unsigned int)prev;
    } else if (coalesce == 2) {
        unsigned int *n = (unsigned int *)prev[0];
        unsigned int *n_next = (unsigned int *)n[4];
        unsigned int *n_prev = (unsigned int *)n[5];
        unsigned int *nn = (unsigned int *)n[0];

        pool[11] += bsize;
        prev[4] = (unsigned int)n_next;
        prev[5] = (unsigned int)n_prev;
        prev[0] = (unsigned int)nn;
        n_prev[4] = (unsigned int)prev;
        n_next[5] = (unsigned int)prev;
        nn[1] = (unsigned int)prev;
        pool[13] = (unsigned int)prev;
    } else {
        unsigned int *n = (unsigned int *)prev[0];
        unsigned int *nn = (unsigned int *)n[0];
        unsigned int *n_next = (unsigned int *)n[4];
        unsigned int *n_prev = (unsigned int *)n[5];

        pool[11] += 16u + bsize;
        prev_prev[0] = (unsigned int)nn;
        nn[1] = (unsigned int)prev_prev;
        n_next[5] = (unsigned int)n_prev;
        n_prev[4] = (unsigned int)n_next;
        pool[13] = (unsigned int)prev_prev;
    }

    preempt = 0;
    waiter = (unsigned int *)pool[16];
    while (waiter != 0) {
        unsigned int *start = (unsigned int *)pool[13];
        unsigned int *cur = start;
        unsigned int avail = 0u;

        do {
            avail = cur[0] - (unsigned int)cur - 16u;
            if (bsize <= avail) {
                if (cur[2] != 0u) {
                    start = cur;
                    break;
                }
                avail = 0u;
            } else {
                cur = (unsigned int *)cur[4];
            }
        } while (cur != start);
        if (avail < bsize)
            break;
        if (pool[10] + 16u + bsize > avail) {
            unsigned int *nxt = (unsigned int *)cur[4];

            nxt[5] = cur[5];
            ((unsigned int *)cur[5])[4] = (unsigned int)nxt;
            if (start == (unsigned int *)pool[13])
                pool[13] = (unsigned int)nxt;
            pool[11] -= avail;
        } else {
            unsigned int *split = (unsigned int *)((unsigned char *)cur + bsize + 16u);
            unsigned int *nxt = (unsigned int *)cur[4];
            unsigned int *prv = (unsigned int *)cur[5];
            unsigned int *cnxt = (unsigned int *)cur[0];

            split[4] = (unsigned int)nxt;
            split[5] = (unsigned int)prv;
            split[1] = (unsigned int)cur;
            split[0] = (unsigned int)cnxt;
            split[2] = 1u;
            split[3] = (unsigned int)pool;
            nxt[5] = (unsigned int)split;
            prv[4] = (unsigned int)split;
            cnxt[1] = (unsigned int)split;
            cur[0] = (unsigned int)split;
            if (start == (unsigned int *)pool[13])
                pool[13] = (unsigned int)split;
            pool[11] -= (16u + bsize);
        }
        cur[2] = 0u;
        pool[15]--;
        CSC_Remove_From_List((struct NuNode **)(pool + 16), (struct NuNode *)waiter);
        waiter[6] = (unsigned int)(cur + 4);
        waiter[7] = 0u;
        rtos_protect(&g_nu_f77c);
        preempt |= sub_0000AF94((void *)waiter[5], 9u);
        rtos_set_protect_ptr(pool + 3);
        rtos_release_protect(&g_nu_f77c);
        waiter = (unsigned int *)pool[16];
    }
    if (preempt != 0)
        rtos_relinquish();
    rtos_unprotect();
    return 0;
}

/* 0x000176D8: allocate aligned block from Nucleus dynamic pool (DMCE_Allocate_Aligned_Memory). */
int sub_000176D8(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend)
{
    unsigned int req;
    unsigned int al;
    unsigned int *start;
    unsigned int *cur;
    unsigned int avail = 0u;
    unsigned int pad = 0u;
    int status;

    rtos_check_stack();
    req = pool[10];
    if (req <= size)
        req = (size + 3u) & ~3u;
    rtos_protect(pool + 3);
    start = (unsigned int *)pool[13];
    al = (align + 3u) & ~3u;
    cur = start;
    do {
        avail = cur[0] - (unsigned int)cur - 16u;
        if (req <= avail) {
            if (cur[2] != 0u) {
                unsigned int data = (unsigned int)(cur + 4);

                if (data % al == 0u) {
                    pad = 0u;
                } else {
                    pad = ((data + al - 1u) / al) * al - data;
                    if (pad < pool[10] + 32u)
                        pad = ((data + pool[10] + al + 31u) / al) * al - data;
                    avail = (pad < avail) ? (avail - pad) : 0u;
                }
            } else {
                pad = 0u;
                avail = 0u;
            }
            if (req <= avail)
                break;
        } else {
            pad = 0u;
        }
        cur = (unsigned int *)cur[4];
    } while (cur != start);

    if (req <= avail) {
        unsigned int *blk;

        if (pad != 0u) {
            unsigned int *nxt = (unsigned int *)cur[0];

            blk = (unsigned int *)((unsigned char *)cur + pad);
            blk[0] = (unsigned int)nxt;
            blk[1] = (unsigned int)cur;
            blk[3] = (unsigned int)pool;
            nxt[1] = (unsigned int)blk;
            cur[0] = (unsigned int)blk;
            pool[11] -= 16u;
        } else {
            blk = cur;
        }
        if (pool[10] + 16u + req > avail) {
            pool[11] -= avail;
            if (cur == blk) {
                unsigned int *prv = (unsigned int *)blk[5];
                unsigned int *nxt = (unsigned int *)blk[4];

                prv[4] = (unsigned int)nxt;
                nxt[5] = (unsigned int)prv;
                if (start == blk)
                    pool[13] = (unsigned int)nxt;
            }
        } else {
            unsigned int *cnxt = (unsigned int *)blk[0];
            unsigned int *split = (unsigned int *)((unsigned char *)blk + req + 16u);

            split[0] = (unsigned int)cnxt;
            split[1] = (unsigned int)blk;
            split[2] = 1u;
            split[3] = (unsigned int)pool;
            cnxt[1] = (unsigned int)split;
            blk[0] = (unsigned int)split;
            pool[11] -= (16u + req);
            if (cur == blk) {
                unsigned int *nxt = (unsigned int *)blk[4];
                unsigned int *prv = (unsigned int *)blk[5];

                split[4] = (unsigned int)nxt;
                split[5] = (unsigned int)prv;
                prv[4] = (unsigned int)split;
                nxt[5] = (unsigned int)split;
                if (start == blk)
                    pool[13] = (unsigned int)split;
            } else {
                unsigned int *nxt = (unsigned int *)cur[4];

                split[5] = (unsigned int)cur;
                split[4] = (unsigned int)nxt;
                nxt[5] = (unsigned int)split;
                cur[4] = (unsigned int)split;
            }
        }
        blk[2] = 0u;
        *out = (unsigned int)(blk + 4);
        status = 0;
    } else if (suspend != 0u) {
        unsigned int node[8];
        unsigned char *task;

        pool[15]++;
        node[0] = 0u;
        node[1] = 0u;
        node[3] = (unsigned int)pool;
        node[4] = req;
        task = (unsigned char *)rtos_get_cur_thread();
        node[5] = (unsigned int)task;
        if (((unsigned char *)pool)[56] != 0u) {
            CSC_Place_On_List((struct NuNode **)(pool + 16), (struct NuNode *)node);
        } else {
            ((unsigned char *)node)[8] = task[26];
            CSC_Priority_Place_On_List((struct NuNode **)(pool + 16), (struct NuNode *)node);
        }
        rtos_protect(&g_nu_f77c);
        *((unsigned int *)((unsigned char *)g_nu_cur_thread + 112)) = (unsigned int)(pool + 3);
        rtos_release_protect(pool + 3);
        sub_0000AC8C(task, 9u, (unsigned int)nu_cleanup_wait_9e18, (unsigned int)node, suspend);
        status = (int)node[7];
        *out = node[6];
    } else {
        *out = 0u;
        status = -32;
    }
    rtos_unprotect();
    return status;
}
