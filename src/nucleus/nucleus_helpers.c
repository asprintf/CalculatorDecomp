/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS C helpers reconstructed from disassembly. */

#include "nucleus.h"

extern void vic_disable_irq(int idx);
extern void Task_Suspend(void *task, unsigned int reason, unsigned int a, unsigned int b, unsigned int ticks);
extern int Dyn_Deallocate(void *p);
extern void Timer_Unlink(unsigned int *tmr);
extern void *ncs_crypto_malloc(unsigned int size);
extern void memcpy_thunk(void *dst, const void *src, unsigned int len);
extern unsigned int nu_check_stack_get_fcc0(void);
extern int nu_invoke_cb_16aa0(unsigned int *obj, unsigned int arg);
extern void rtos_build_hisr_frame(void *hisr);
extern void rtos_set_cur_hisr(void *hisr);
extern void rtos_expire_timer(void *timer);
extern int Sem_Release();
extern int Sem_Delete();
extern unsigned int g_nu_f794[];
extern int g_nu_fc4c;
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

/* Clean-room Nucleus PLUS v1.15 internal structs (offsets verified from ROM). */
struct NuSem {
    struct NuNode created;       /* +0x00 (12 B w/ trailing pad) */
    unsigned int id;             /* +0x0C ("SEMA") */
    char name[8];                /* +0x10 */
    unsigned int instances;      /* +0x18 */
    unsigned char fifo_suspend;  /* +0x1C */
    unsigned char pad_1d[3];     /* +0x1D */
    unsigned int tasks_waiting;  /* +0x20 */
    struct NuNode *susp_list;    /* +0x24 */
};

struct NuSemSusp {
    struct NuNode link;          /* +0x00 (priority at +0x08) */
    struct NuSem *sem;           /* +0x0C */
    void *task;                  /* +0x10 */
    int status;                  /* +0x14 */
};

struct NuDynBlk {
    struct NuDynBlk *next;       /* +0x00 */
    struct NuDynBlk *prev;       /* +0x04 */
    unsigned int free;           /* +0x08 */
    struct NuDynPool *pool;      /* +0x0C */
    struct NuDynBlk *next_free;  /* +0x10 */
    struct NuDynBlk *prev_free;  /* +0x14 */
};

struct NuDynPool {
    struct NuNode created;       /* +0x00 (12 B w/ trailing pad) */
    unsigned int protect[2];     /* +0x0C */
    unsigned int id;             /* +0x14 ("DYNA") */
    char name[8];                /* +0x18 */
    void *start_addr;            /* +0x20 */
    unsigned int pool_size;      /* +0x24 */
    unsigned int min_alloc;      /* +0x28 */
    unsigned int available;      /* +0x2C */
    struct NuDynBlk *mem_list;   /* +0x30 */
    struct NuDynBlk *search_ptr; /* +0x34 */
    unsigned char fifo_suspend;  /* +0x38 */
    unsigned char pad_39[3];     /* +0x39 */
    unsigned int tasks_waiting;  /* +0x3C */
    struct NuNode *susp_list;    /* +0x40 */
};

struct NuDynSusp {
    struct NuNode link;          /* +0x00 (priority at +0x08) */
    struct NuDynPool *pool;      /* +0x0C */
    unsigned int req_size;       /* +0x10 */
    void *task;                  /* +0x14 */
    void *ret_ptr;               /* +0x18 */
    int status;                  /* +0x1C */
};

struct NuPartPool {
    struct NuNode created;       /* +0x00 (12 B w/ trailing pad) */
    unsigned int id;             /* +0x0C */
    char name[8];                /* +0x10 */
    unsigned int pad_18[3];      /* +0x18 */
    unsigned int available;      /* +0x24 */
    unsigned int allocated;      /* +0x28 */
    void *available_list;        /* +0x2C */
    unsigned char fifo_suspend;  /* +0x30 */
    unsigned char pad_31[3];     /* +0x31 */
    unsigned int tasks_waiting;  /* +0x34 */
    struct NuNode *susp_list;    /* +0x38 */
};

struct NuPartSusp {
    struct NuNode link;          /* +0x00 (priority at +0x08) */
    struct NuPartPool *pool;     /* +0x0C */
    void *task;                  /* +0x10 */
    void *ret_ptr;               /* +0x14 */
    int status;                  /* +0x18 */
};

struct NuTask {
    struct NuNode created;       /* +0x00 (12 B w/ trailing pad) */
    unsigned int id;             /* +0x0C ("TASK") */
    char name[8];                /* +0x10 */
    unsigned char status;        /* +0x18 */
    unsigned char delayed_susp;  /* +0x19 */
    unsigned char priority;      /* +0x1A */
    unsigned char preempt;       /* +0x1B */
    unsigned int scheduled;      /* +0x1C */
    unsigned int cur_slice;      /* +0x20 */
    void *stack_start;           /* +0x24 */
    void *stack_end;             /* +0x28 */
    void *stack_ptr;             /* +0x2C */
    unsigned int stack_size;     /* +0x30 */
    unsigned int stack_min;      /* +0x34 */
    unsigned int protect[2];     /* +0x38 */
    unsigned int time_slice;     /* +0x40 */
    struct NuTask *ready_prev;   /* +0x44 */
    struct NuTask *ready_next;   /* +0x48 */
    unsigned int prio_group;     /* +0x4C */
    struct NuTask **prio_head;   /* +0x50 */
    unsigned char *prio_grp_b;   /* +0x54 */
    unsigned char prio_bit;      /* +0x58 */
    unsigned char saved_status;  /* +0x59 */
    unsigned char signal_active; /* +0x5A */
    unsigned char pad_5b;        /* +0x5B */
    void (*entry)(void);         /* +0x5C */
    unsigned int argc;           /* +0x60 */
    void *argv;                  /* +0x64 */
    void (*cleanup)(unsigned int);/* +0x68 */
    unsigned int cleanup_info;   /* +0x6C */
    void *susp_protect;          /* +0x70 */
    unsigned int timer_active;   /* +0x74 */
    unsigned int timer_link[5];  /* +0x78 */
    unsigned int sig_8c[3];      /* +0x8C */
};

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

/* 0x000096B4: moved to src/misc_leaf4.c (-Os). */

/* 0x0000988C: remove suspended node from owner's wait list at +0x24. */
void nu_cleanup_wait_988c(struct NuWaitNode *n)
{
    struct NuSemSusp *s = (struct NuSemSusp *)n;
    struct NuSem *sem = s->sem;
    s->status = -50;
    sem->tasks_waiting--;
    CSC_Remove_From_List(&s->sem->susp_list, &s->link);
}

/* 0x00009E18: remove suspended node from owner's wait list at +0x40. */
void nu_cleanup_wait_9e18(struct NuWaitNode *n)
{
    struct NuDynSusp *s = (struct NuDynSusp *)n;
    struct NuDynPool *pool = s->pool;
    s->status = -50;
    s->ret_ptr = 0;
    pool->tasks_waiting--;
    CSC_Remove_From_List(&s->pool->susp_list, &s->link);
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
    struct NuPartSusp *s = (struct NuPartSusp *)n;
    struct NuPartPool *pool = s->pool;
    s->status = -50;
    s->ret_ptr = 0;
    pool->tasks_waiting--;
    CSC_Remove_From_List(&s->pool->susp_list, &s->link);
}

/* 0x000172C4 */
void nu_call_17240_if_linked(unsigned int *obj)
{
    if (obj[3])
        Timer_Unlink(obj);
}

/* 0x00017A90 */
void ncs_crypto_free(void *p)
{
    if (Dyn_Deallocate(p))
        g_ncs_fe44 = 3;
}

/* 0x0001A834 */
int nu_wrap_98b4(void *p)
{
    return Sem_Release(p) ? -1 : 0;
}

/* 0x0001A848 */
int nu_wrap_99fc(void *p)
{
    int r = Sem_Obtain(p);
    if (r == 0) return 0;
    if (r == -50) return 1;
    return -1;
}

/* 0x0001A868 */
int nu_wrap_9ad0_free(void *p)
{
    int r = Sem_Delete(p);
    if (r != 0)
        return -1;
    ncs_crypto_free(p);
    return 0;
}

/* 0x0000AF04: sleep current Nucleus task for the given tick count. */
void nu_sleep_task(unsigned int ticks)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    Task_Suspend(g_nu_cur_thread, 2u, 0u, 0u, ticks);
    rtos_unprotect();
}

/* 0x0000AF4C: terminate Nucleus task unconditionally. */
int nu_terminate_task(void *task)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    Task_Suspend(task, 1u, 0u, 0u, 0xFFFFFFFFu);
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
int RingBuf_Init(unsigned int *obj, unsigned int a2, unsigned int a3)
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
unsigned int Dyn_List_Pointers(unsigned int *out, unsigned int max)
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
unsigned int Drv_List_Pointers(unsigned int *out, unsigned int max)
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

/* 0x00017B34: reallocate block via ncs_crypto_malloc, copying up to old size. */
void *Dyn_Reallocate(void *ptr, unsigned int new_size)
{
    void *np = ncs_crypto_malloc(new_size);

    if (ptr && np) {
        unsigned int old_size = *(unsigned int *)((unsigned char *)ptr - 16) - (unsigned int)ptr;
        if (old_size > new_size)
            old_size = new_size;
        memcpy_thunk(np, ptr, old_size);
        ncs_crypto_free(ptr);
    }
    return np;
}

/* 0x00011C28: query up to 50 drivers with command 0x67, returning max byte value. */
unsigned int Drv_Query_Max_Cmd67(void)
{
    unsigned int *ptrs[50];
    unsigned int n = nu_check_stack_get_fcc0();
    unsigned int max = 0;
    unsigned int i;

    if (n > 50u)
        n = 50u;
    n = Drv_List_Pointers((unsigned int *)ptrs, n);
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
void Drv_Broadcast_Request(const void *req_in, int reverse)
{
    unsigned int *ptrs[50];
    unsigned int req[10];
    unsigned int n = nu_check_stack_get_fcc0();
    unsigned int i;
    int idx;

    if (n > 50u)
        n = 50u;
    n = Drv_List_Pointers((unsigned int *)ptrs, n);
    idx = reverse ? (int)(n - 1u) : 0;
    for (i = 0; i < n; i++) {
        memcpy_thunk(req, req_in, 40u);
        nu_invoke_cb_16aa0(ptrs[idx], (unsigned int)req);
        idx += reverse ? -1 : 1;
    }
}

/* 0x00007E7C: pop one byte from ring buffer under rtos_protect. */
int RingBuf_Pop(unsigned int *rb, unsigned char *out)
{
    int rc;

    rtos_protect(rb);
    if ((int)rb[6] > 0) {
        rc = 0;
        *out = ((const unsigned char *)rb[2])[rb[4]];
        rb[4] = (rb[4] + 1u) % rb[3];
        rb[6]--;
    } else {
        rc = -51;
    }
    rtos_unprotect();
    return rc;
}

/* 0x00007EDC: push one byte into ring buffer under rtos_protect. */
int RingBuf_Push(unsigned int *rb, unsigned char byte)
{
    int rc;

    rtos_protect(rb);
    if (rb[6] < rb[3]) {
        rc = 0;
        ((unsigned char *)rb[2])[rb[5]] = byte;
        rb[5] = (rb[5] + 1u) % rb[3];
        rb[6]++;
    } else {
        rc = -51;
    }
    rtos_unprotect();
    return rc;
}

/* 0x0000992C: clean-room semaphore control block init and list registration. */
int Sem_Create(unsigned char *sem_p, const char *name, unsigned int init_count, int suspend_type)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int i;

    rtos_check_stack();
    sem->id = 0u;
    for (i = 0; i < 8; i++)
        sem->name[i] = name[i];
    sem->instances = init_count;
    if (suspend_type == 6)
        sem->fifo_suspend = 1u;
    else
        sem->fifo_suspend = 0u;
    sem->susp_list = 0;
    sem->tasks_waiting = 0u;
    sem->created.prev = 0;
    sem->created.next = 0;
    rtos_protect(&g_nu_f714);
    sem->id = 0x53454D41u;
    CSC_Place_On_List((struct NuNode **)&g_nu_f710, &sem->created);
    g_nu_f71c++;
    rtos_unprotect();
    return 0;
}

/* 0x0000A9C0: rotate task ready list on time-slice expiration and reset slice. */
void Task_Time_Slice(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    if (task->status == 0u && task->preempt != 0u) {
        struct NuTask *next = task->ready_next;
        if (task != next || task->priority != (unsigned char)g_nu_fc4c) {
            *task->prio_head = next;
            rtos_set_cur_hisr((void *)g_nu_f794[g_nu_fc4c]);
        }
    }
    task->cur_slice = task->time_slice;
    rtos_unprotect();
}

/* 0x0000B518: clean-room HISR control block init and list registration. */
int Hisr_Create(unsigned char *hisr, const char *name, unsigned int entry,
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
int Drv_Create(unsigned char *drv, const char *name, unsigned int assign_fn)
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
void Timer_Unlink(unsigned int *tmr)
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
int Lisr_Register(int vec, unsigned int handler, unsigned int *old_out)
{
    int rc = 0;

    rtos_check_stack();
    if (vec > 32)
        return -27;
    rtos_protect(&g_nu_fc54);
    if (!handler) {
        unsigned char slot = g_nu_fc20[vec];
        if (slot) {
            *old_out = g_nu_fb9c[slot];
            g_nu_fc20[vec] = 0u;
            g_nu_fb9c[slot] = 0u;
        } else {
            rc = -37;
        }
    } else {
        unsigned char slot = g_nu_fc20[vec];
        if (slot) {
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
    }
    rtos_unprotect();
    return rc;
}

/* 0x000113E8: handle driver-level ioctl commands (1, 2, 3, 110, 111, 120, 121). */
void Drv_Common_Ioctl(unsigned int *drv, unsigned int *req)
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
void Kern_Init_Globals(void)
{
    int i;

    g_nu_f790 = 0u;
    g_nu_fc60 = 0u;
    for (i = 0; i < 256; i++)
        g_nu_f794[i] = 0u;
    g_nu_fc5c = 0u;
    for (i = 0; i < 32; i++)
        g_nu_f74c[i] = 0u;
    g_nu_fc4c = 256;
    g_nu_fc50 = 0u;
    g_nu_f748 = 0u;
    g_nu_cur_thread = 0u;
    g_nu_fb94 = 0u;
    g_nu_f778 = 0u;
    for (i = 0; i < 3; i++) {
        g_nu_f730[i] = 0u;
        g_nu_f73c[i] = 0u;
    }
    for (i = 0; i < 33; i++)
        g_nu_fc20[i] = 0u;
    for (i = 0; i < 33; i++)
        g_nu_fb9c[i] = 0u;
    g_nu_fc64 = 0u;
    g_nu_f76c = 0u;
    g_nu_f770 = 0u;
    g_nu_f77c = 0u;
    g_nu_fc54 = 0u;
    g_nu_f788 = 0u;
    g_nu_fc48 = 0u;
}

/* 0x0001695C: moved to src/misc_leaf4.c (-Os). */

/* 0x00017B80: initialize NCS allocator handle and create NCS_SEM1..3 once. */
int Ncs_Init_Sems(unsigned int alloc_handle)
{
    int rc;

    if (g_ncs_init_f6e0 == 1u)
        return 0;
    if (alloc_handle == 0u)
        return -5251;
    g_ncs_fe40 = alloc_handle;
    rc = Sem_Create(g_ncs_sem1_fdf0, "NCS_SEM1", 1u, 6);
    if (rc == 0) {
        rc = Sem_Create(g_ncs_sem2_fe18, "NCS_SEM2", 1u, 6);
        if (rc == 0)
            rc = Sem_Create(g_ncs_sem3_fdc8, "NCS_SEM3", 1u, 6);
    }
    g_ncs_init_f6e0 = 1u;
    return rc;
}

/* 0x0001A890: allocate and create an "SSL" semaphore with initial count. */
void *Ncs_Create_Ssl_Sem(unsigned int init_count)
{
    unsigned char *sem = (unsigned char *)ncs_crypto_malloc(40u);
    void *ret = 0;

    if (sem) {
        memset(sem, 0, 40u);
        if (Sem_Create(sem, "SSL", init_count, 6) == 0)
            ret = sem;
    }
    return ret;
}

/* 0x0001C840, 0x0001D93C: moved to src/misc_leaf4.c (-Os). */
extern int Dyn_Allocate(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int suspend);
extern int Dyn_Allocate_Aligned(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend);
extern void Timer_Init(void);
extern int Kern_App_Init(unsigned int arg);
extern void Timer_Process_Expired(void);
extern void fatal_error_handler(int code);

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
void Lisr_Dispatch(unsigned int irq)
{
    unsigned char idx = g_nu_fc20[irq];

    if (idx != 0u) {
        ((void (*)(void))g_nu_fb9c[idx])();
        return;
    }
    g_nu_f784 = irq;
    if (irq != 0u)
        fatal_error_handler(4);
}

/* 0x0000AEB0: clean up current thread callback and suspend with status 11. */
void Task_Shell_Exit(void)
{
    unsigned int *cur = (unsigned int *)g_nu_fc50;

    ((void (*)(unsigned int, unsigned int))cur[92 / 4])(cur[96 / 4], cur[100 / 4]);
    rtos_protect(&g_nu_f77c);
    Task_Suspend((void *)g_nu_fc50, 11u, 0u, 0u, (unsigned int)-1);
}

/* 0x000112DC: allocate aligned count u32 words (no suspend) from pool g_nu_fc68 and zero them. */
void *Dyn_Alloc_Zero_Words(unsigned int count, unsigned int align)
{
    void *p;

    if (Dyn_Allocate_Aligned(&g_nu_fc68, (unsigned int *)&p, count << 2, align, 0u) != 0)
        return 0;
    zero_u32_array(p, count);
    return p;
}

/* 0x00016A3C: run Nucleus subsystem initialization sequence and enter scheduler. */
void Kern_System_Init(unsigned int arg)
{
    g_nu_fcb4 = 1u;
    nucleus_banner_ref();
    nu_init_17a0c();
    nu_init_17a4c();
    Kern_Init_Globals();
    nu_init_16d58();
    nu_init_171c4();
    nu_init_16d84();
    nu_init_171fc();
    nu_init_17a20();
    nu_init_17198();
    nu_init_179e0();
    Timer_Init();
    nu_init_16d2c();
    Kern_App_Init(arg);
    g_nu_fcb4 = 2u;
    rtos_schedule();
}

/* 0x00017570: SYSTEM H timer HISR entry — expire delta timers and run task time-slice rotation. */
void Timer_Hisr_Entry(void)
{
    unsigned int task;

    if (g_nu_fd68 != 2u) {
        task = rtos_get_active_timer();
        if (task == 0u)
            return;
    } else {
        Timer_Process_Expired();
        task = rtos_get_active_timer();
        if (task == 0u)
            return;
    }
    g_nu_fcd8 = 1u;
    Task_Time_Slice((unsigned char *)task);
    g_nu_fd54 = 0u;
}

extern unsigned int fatal_set_hook0(unsigned int val);
extern unsigned int fatal_set_mode(unsigned int val);
extern void boot_stage1_init(void);
extern void fatal_error_handler(int code);
extern int Task_Create(void *tcb, const char *name, void (*entry)(void),
                        unsigned int argc, void *argv, void *stack,
                        unsigned int stack_size, unsigned int prio,
                        unsigned int slice, unsigned int preempt, unsigned int auto_start);
extern int Task_Resume(void *task, unsigned char reason);
extern void rtos_relinquish(void);
extern void rtos_release_protect(void *p);
extern void rtos_set_protect_ptr(void *p);
extern unsigned int g_nu_f77c;
extern void *rtos_get_cur_thread(void);

/* 0x000096D0: record start tick and arg, configure fatal hooks, create Main task. */
int Kern_App_Init(unsigned int arg)
{
    unsigned char *base = (unsigned char *)&g_nu_tick_start;
    int r;

    *(unsigned int *)(base + 0x20ACu) = arg;
    *(unsigned int *)(base + 0u) = rtos_get_clock();
    fatal_set_hook0(0x00009684u);
    fatal_set_mode(1u);
    r = Task_Create(base + 4u, "Main", boot_stage1_init, 0u, 0,
                     base + 0xACu, 0x2000u, 20u, 5u, 10u, 12u);
    if (r != 0)
        fatal_error_handler(r);
    return r;
}

/* 0x0000B158: expire task/timer notification and resume waiting task. */
void Task_Timeout(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;
    void *prot;
    unsigned int state;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    prot = task->susp_protect;
    if (task->signal_active)
        state = task->saved_status;
    else
        state = task->status;
    rtos_unprotect();
    if (prot)
        rtos_protect(prot);
    rtos_protect(&g_nu_f77c);
    if ((task->status == state || (task->signal_active && task->saved_status == state))
        && task->timer_active != 0u
        && task->timer_link[1] == 0u) {
        void (*cb)(unsigned int) = task->cleanup;
        task->timer_active = 0u;
        if (cb)
            cb(task->cleanup_info);
        Task_Resume(task, state);
    }
    if (prot) {
        rtos_set_protect_ptr(prot);
        rtos_release_protect(&g_nu_f77c);
    }
    rtos_unprotect();
}

/* 0x00016AC8: release active protection and suspend current task with reason 10. */
int Task_Wait_Protect(unsigned int a0, unsigned int a1, unsigned int a2)
{
    void *prot;
    void *cur;

    rtos_check_stack();
    prot = (void *)((struct NuTask *)g_nu_cur_thread)->protect[0];
    rtos_protect(&g_nu_f77c);
    if (prot) {
        rtos_release_protect(prot);
        ((struct NuTask *)g_nu_cur_thread)->susp_protect = prot;
    }
    cur = rtos_get_cur_thread();
    Task_Suspend(cur, 10u, a0, a1, a2);
    return 0;
}

/* 0x00016DE0: deallocate block to fixed-size partition pool and wake first waiter. */
int Part_Deallocate(void *ptr)
{
    unsigned int *hdr = (unsigned int *)((unsigned char *)ptr - 8u);
    struct NuPartPool *pool;

    rtos_check_stack();
    pool = (struct NuPartPool *)hdr[1];
    rtos_protect(&g_nu_f77c);
    if (pool->tasks_waiting != 0u) {
        struct NuPartSusp *wait;
        pool->tasks_waiting--;
        wait = (struct NuPartSusp *)pool->susp_list;
        CSC_Remove_From_List(&pool->susp_list, &wait->link);
        wait->status = 0;
        wait->ret_ptr = ptr;
        if (Task_Resume(wait->task, 8u) != 0)
            rtos_relinquish();
    } else {
        unsigned int av = pool->available;
        unsigned int al = pool->allocated;
        void *lst = pool->available_list;
        pool->available = av + 1u;
        pool->allocated = al - 1u;
        hdr[0] = (unsigned int)lst;
        pool->available_list = hdr;
    }
    rtos_unprotect();
    return 0;
}

extern unsigned int g_nu_fd48;
extern unsigned int g_nu_fd50;
extern unsigned int g_nu_fcec;
extern void rtos_start_timer(unsigned int ticks);
extern int Timer_Insert(unsigned int *tmr, unsigned int time);

/* 0x00016FB8: allocate block from fixed-size partition pool, optionally suspending. */
int Part_Allocate(unsigned char *pool_p, void **out, int suspend)
{
    struct NuPartPool *pool = (struct NuPartPool *)pool_p;
    unsigned int avail;
    int status;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    avail = pool->available;
    if (avail != 0u) {
        unsigned int *blk = (unsigned int *)pool->available_list;
        pool->available = avail - 1u;
        pool->allocated = pool->allocated + 1u;
        pool->available_list = (void *)blk[0];
        blk[0] = 0u;
        *out = blk + 2;
        status = 0;
    } else if (suspend != 0) {
        struct NuPartSusp wait_rec;
        struct NuTask *cur;
        wait_rec.link.next = 0;
        wait_rec.link.prev = 0;
        wait_rec.pool = pool;
        pool->tasks_waiting++;
        cur = (struct NuTask *)rtos_get_cur_thread();
        wait_rec.task = cur;
        if (pool->fifo_suspend != 0u) {
            CSC_Place_On_List(&pool->susp_list, &wait_rec.link);
        } else {
            wait_rec.link.priority = cur->priority;
            CSC_Priority_Place_On_List(&pool->susp_list, &wait_rec.link);
        }
        Task_Suspend(cur, 8u, 0x00016DB0u, (unsigned int)&wait_rec, (unsigned int)suspend);
        status = wait_rec.status;
        *out = wait_rec.ret_ptr;
    } else {
        status = -34;
    }
    rtos_unprotect();
    return status;
}

/* 0x00017430: process expired software timers and reschedule next tick. */
void Timer_Process_Expired(void)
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
            unsigned int resched;
            tmr[32] = 0u;
            *(unsigned int *)(tmr + 36) = *(unsigned int *)(tmr + 36) + 1u;
            Timer_Unlink(head);
            resched = *(unsigned int *)(tmr + 44);
            if (resched != 0u) {
                tmr[32] = 1u;
                Timer_Insert(head, resched);
            }
            rtos_unprotect();
            cb(arg);
        } else {
            void *task = (void *)head[2];
            Timer_Unlink(head);
            rtos_unprotect();
            Task_Timeout((unsigned char *)task);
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
int Dyn_Create_Pool(unsigned char *pool_p, const unsigned char *name, unsigned int *mem_p,
                 unsigned int size, unsigned int min_alloc, unsigned char suspend_type)
{
    struct NuDynPool *pool = (struct NuDynPool *)pool_p;
    struct NuDynBlk *mem = (struct NuDynBlk *)mem_p;
    unsigned int aligned_min;
    unsigned int aligned_size;
    unsigned int avail;
    struct NuDynBlk *tail;
    int i;

    rtos_check_stack();
    pool->id = 0u;
    for (i = 0; i < 8; i++)
        pool->name[i] = (char)name[i];
    aligned_size = size & ~3u;
    pool->pool_size = aligned_size;
    if (min_alloc > 27u)
        aligned_min = (min_alloc + 3u) & ~3u;
    else
        aligned_min = 28u;
    if (suspend_type == 6u)
        pool->fifo_suspend = 1u;
    else
        pool->fifo_suspend = 0u;
    avail = aligned_size - 40u;
    pool->available = avail;
    pool->min_alloc = aligned_min;
    pool->start_addr = mem;
    pool->susp_list = 0;
    pool->tasks_waiting = 0u;
    pool->created.prev = 0;
    pool->created.next = 0;
    pool->mem_list = mem;
    pool->search_ptr = mem;
    mem->free = 1u;
    mem->pool = pool;
    tail = (struct NuDynBlk *)((unsigned char *)mem + avail + 16u);
    mem->next = tail;
    mem->prev = tail;
    mem->next_free = tail;
    mem->prev_free = tail;
    tail->next = mem;
    tail->prev = mem;
    tail->free = 0u;
    tail->pool = pool;
    tail->next_free = mem;
    tail->prev_free = mem;
    pool->protect[0] = 0u;
    rtos_protect(&g_nu_f728);
    pool->id = 0x44594E41u;
    CSC_Place_On_List((struct NuNode **)&g_nu_f724, &pool->created);
    g_nu_f720++;
    rtos_unprotect();
    return 0;
}

/* 0x0000B29C: terminate a task control block and remove any active timer. */
int Task_Terminate(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;
    int status = 0;

    rtos_check_stack();
    if (task == (struct NuTask *)g_nu_cur_thread) {
        rtos_protect(&g_nu_f77c);
        Task_Suspend(task, 12u, 0u, 0u, (unsigned int)-1);
    } else {
        rtos_protect(&g_nu_f77c);
        while (task->status != 11u && task->status != 12u) {
            void *prot;
            unsigned int st = task->status;
            if (st == 0u) {
                Task_Suspend(task, 12u, 0u, 0u, (unsigned int)-1);
            } else {
                prot = task->susp_protect;
                rtos_unprotect();
                if (prot)
                    rtos_protect(prot);
                rtos_protect(&g_nu_f77c);
                if (task->status == st && task->susp_protect == prot) {
                    if (task->cleanup)
                        task->cleanup(task->cleanup_info);
                    task->status = 12u;
                    if (task->timer_active) {
                        nu_call_17240_if_linked(task->timer_link);
                        task->timer_active = 0u;
                    }
                }
                if (prot) {
                    rtos_release_protect(prot);
                    task->susp_protect = 0;
                }
            }
            rtos_unprotect();
            rtos_protect(&g_nu_f77c);
        }
        rtos_unprotect();
    }
    return status;
}

/* 0x000172D4: insert software timer node into delta list and arm hardware timer. */
int Timer_Insert(unsigned int *node, unsigned int time)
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
void Task_Suspend(void *task_p, unsigned int reason, unsigned int cleanup, unsigned int info, unsigned int ticks)
{
    struct NuTask *task = (struct NuTask *)task_p;

    rtos_check_stack();
    if (ticks != (unsigned int)-1) {
        task->timer_active = 1u;
        thunk_172d4(task->timer_link, (int)ticks);
    }
    while (task != (struct NuTask *)g_nu_cur_thread && task->protect[0] != 0u) {
        rtos_unprotect();
        rtos_force_protect(task);
        rtos_protect(&g_nu_f77c);
    }
    if (task->status != 0u) {
        if (reason == 1u)
            task->delayed_susp = 1u;
        return;
    }
    task->status = (unsigned char)reason;
    task->cleanup = (void (*)(unsigned int))cleanup;
    task->cleanup_info = info;
    {
        struct NuTask **head_pp = task->prio_head;
        struct NuTask *next = task->ready_next;
        if (task == next) {
            task->ready_prev = 0;
            task->ready_next = 0;
            *head_pp = 0;
            *task->prio_grp_b &= (unsigned char)(~task->prio_bit);
            if (*task->prio_grp_b == 0u)
                g_nu_fc5c &= ~task->prio_group;
            if (task->priority == (unsigned char)g_nu_fc4c) {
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
            struct NuTask *prev = task->ready_prev;
            prev->ready_next = next;
            next->ready_prev = prev;
            if (task == *head_pp)
                *head_pp = next;
            task->ready_prev = 0;
            task->ready_next = 0;
        }
    }
    if (task == (struct NuTask *)g_nu_fc50) {
        if (g_nu_fc4c > 255u)
            rtos_set_cur_hisr(0);
        else
            rtos_set_cur_hisr((void *)g_nu_f794[g_nu_fc4c]);
    }
    if (task == (struct NuTask *)g_nu_cur_thread)
        rtos_relinquish();
}

/* 0x0000AF94: resume a suspended task control block and return whether preemption is needed. */
int Task_Resume(void *task_p, unsigned char reason)
{
    struct NuTask *task = (struct NuTask *)task_p;
    int status = 0;

    rtos_check_stack();
    if (task->status == reason) {
        if (!task->signal_active) {
            task->susp_protect = 0;
            task->cleanup = 0;
            task->cleanup_info = 0u;
        }
        if (task->timer_active && !task->signal_active) {
            nu_call_17240_if_linked(task->timer_link);
            task->timer_active = 0u;
        }
        if (task->delayed_susp) {
            task->status = 1u;
            task->delayed_susp = 0u;
        } else {
            struct NuTask **head_pp = task->prio_head;
            struct NuTask *head;
            task->status = 0u;
            head = *head_pp;
            if (head) {
                struct NuTask *tail = head->ready_prev;
                task->ready_prev = tail;
                tail->ready_next = task;
                task->ready_next = head;
                head->ready_prev = task;
            } else {
                task->ready_prev = task;
                task->ready_next = task;
                *head_pp = task;
                g_nu_fc5c |= task->prio_group;
                *task->prio_grp_b |= task->prio_bit;
                if ((int)task->priority < g_nu_fc4c) {
                    g_nu_fc4c = (int)task->priority;
                    if (g_nu_fc50) {
                        if (((struct NuTask *)g_nu_fc50)->preempt || g_nu_fcb4 == 1u) {
                            rtos_set_cur_hisr(task);
                            if (g_nu_cur_thread && ((struct NuTask *)g_nu_cur_thread)->id == 0x5441534Bu)
                                status = 1;
                        }
                    } else {
                        rtos_set_cur_hisr(task);
                    }
                }
            }
        }
    } else {
        if (reason == 1u)
            task->delayed_susp = 0u;
        if (task->saved_status == reason && task->signal_active) {
            task->saved_status = 0u;
            if (task->timer_active) {
                nu_call_17240_if_linked(task->timer_link);
                task->timer_active = 0u;
            }
        }
    }
    return status;
}

/* 0x0000B608: create and optionally start a Nucleus task control block. */
int Task_Create(void *tcb_p, const char *name, void (*entry)(void),
                 unsigned int argc, void *argv, void *stack,
                 unsigned int stack_size, unsigned int prio,
                 unsigned int slice, unsigned int preempt, unsigned int auto_start)
{
    struct NuTask *tcb = (struct NuTask *)tcb_p;
    unsigned char p = (unsigned char)prio;
    int i;

    rtos_check_stack();
    tcb->id = 0u;
    for (i = 0; i < 8; i++)
        tcb->name[i] = name[i];
    tcb->entry = entry;
    tcb->argc = argc;
    tcb->argv = argv;
    tcb->status = 1u;
    tcb->cur_slice = slice;
    tcb->delayed_susp = 0u;
    tcb->scheduled = 0u;
    tcb->time_slice = slice;
    tcb->protect[0] = 0u;
    tcb->susp_protect = 0;
    tcb->cleanup = 0;
    tcb->cleanup_info = 0u;
    tcb->preempt = ((unsigned char)preempt == 10u) ? 1u : 0u;
    tcb->stack_start = stack;
    tcb->prio_group = 1u << (p >> 3);
    tcb->prio_grp_b = &g_nu_f74c[p >> 3];
    tcb->prio_head = (struct NuTask **)&g_nu_f794[p];
    tcb->prio_bit = (unsigned char)(1u << (p & 7u));
    tcb->stack_min = stack_size;
    tcb->stack_end = 0;
    tcb->stack_size = stack_size;
    tcb->priority = p;
    tcb->created.prev = 0;
    tcb->created.next = 0;
    tcb->ready_prev = 0;
    tcb->ready_next = 0;
    rtos_build_task_frame(tcb);
    tcb->timer_active = 0u;
    tcb->sig_8c[0] = 0u;
    tcb->sig_8c[1] = 0u;
    tcb->sig_8c[2] = 0u;
    tcb->signal_active = 0u;
    nu_list_node_init(tcb->timer_link, (unsigned int)tcb);
    rtos_protect(&g_nu_f770);
    tcb->id = 0x5441534Bu;
    CSC_Place_On_List((struct NuNode **)&g_nu_f790, &tcb->created);
    g_nu_fc60++;
    rtos_unprotect();
    if ((unsigned char)auto_start == 12u) {
        rtos_protect(&g_nu_f77c);
        if (Task_Resume(tcb, 1u) != 0)
            rtos_relinquish();
        else
            rtos_unprotect();
    }
    return 0;
}



/* 0x000098B4: release Nucleus semaphore (SMCE_Release_Semaphore). */
int Sem_Release(unsigned int *sem_p)
{
    struct NuSem *sem = (struct NuSem *)sem_p;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    if (sem->tasks_waiting) {
        struct NuSemSusp *node;

        sem->tasks_waiting--;
        node = (struct NuSemSusp *)sem->susp_list;
        CSC_Remove_From_List(&sem->susp_list, &node->link);
        node->status = 0;
        if (Task_Resume(node->task, 6u))
            rtos_relinquish();
    } else {
        sem->instances++;
    }
    rtos_unprotect();
    return 0;
}

/* 0x000099FC: obtain Nucleus semaphore (SMCE_Obtain_Semaphore). */
int Sem_Obtain(unsigned int *sem_p, unsigned int suspend)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int status;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    if (sem->instances != 0u) {
        sem->instances--;
        status = 0;
    } else if (suspend != 0u) {
        struct NuSemSusp node;
        struct NuTask *task;

        node.link.next = 0;
        sem->tasks_waiting++;
        node.link.prev = 0;
        node.sem = sem;
        task = (struct NuTask *)rtos_get_cur_thread();
        node.task = task;
        if (sem->fifo_suspend != 0u) {
            CSC_Place_On_List(&sem->susp_list, &node.link);
        } else {
            node.link.priority = task->priority;
            CSC_Priority_Place_On_List(&sem->susp_list, &node.link);
        }
        Task_Suspend(task, 6u, (unsigned int)nu_cleanup_wait_988c, (unsigned int)&node, suspend);
        status = node.status;
    } else {
        status = -51;
    }
    rtos_unprotect();
    return status;
}

/* 0x00009AD0: delete Nucleus semaphore (SMCE_Delete_Semaphore). */
int Sem_Delete(unsigned int *sem_p)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int preempt = 0;
    struct NuSemSusp *node;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    sem->id = 0u;
    rtos_unprotect();
    rtos_protect(&g_nu_f714);
    CSC_Remove_From_List((struct NuNode **)&g_nu_f710, &sem->created);
    g_nu_f71c--;
    node = (struct NuSemSusp *)sem->susp_list;
    if (node != 0) {
        do {
            struct NuSemSusp *next;
            rtos_protect(&g_nu_f77c);
            node->status = -48;
            next = (struct NuSemSusp *)node->link.next;
            preempt |= Task_Resume(node->task, 6u);
            if ((struct NuSemSusp *)sem->susp_list == next)
                node = 0;
            else
                node = next;
            rtos_set_protect_ptr(&g_nu_f714);
            rtos_release_protect(&g_nu_f77c);
        } while (node != 0);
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
extern void Timer_Hisr_Entry(void);
extern void fatal_error_handler(int code);

void Timer_Init(void)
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
    g_nu_fce4 = 0u;
    g_nu_fcf0[3] = 0u;
    if (Hisr_Create((unsigned char *)g_nu_fcf0, "SYSTEM H", (unsigned int)Timer_Hisr_Entry, g_nu_fd5c, g_nu_fd60, g_nu_fd6c) != 0)
        fatal_error_handler(1);
}

/* 0x0000A360: allocate memory from Nucleus dynamic pool (DMCE_Allocate_Memory). */
int Dyn_Allocate(unsigned int *pool_p, unsigned int *out, unsigned int size, unsigned int suspend)
{
    struct NuDynPool *pool = (struct NuDynPool *)pool_p;
    unsigned int req;
    struct NuDynBlk *start;
    struct NuDynBlk *cur;
    unsigned int avail = 0u;
    int status;

    rtos_check_stack();
    req = pool->min_alloc;
    if (req <= size)
        req = (size + 3u) & ~3u;
    rtos_protect(pool->protect);
    start = pool->search_ptr;
    cur = start;
    do {
        avail = (unsigned int)cur->next - (unsigned int)cur - 16u;
        if (req <= avail) {
            if (cur->free != 0u)
                break;
            avail = 0u;
        }
        cur = cur->next_free;
    } while (cur != start);

    if (req <= avail) {
        struct NuDynBlk *next;

        if (pool->min_alloc + 16u + req > avail) {
            next = cur->next_free;
            next->prev_free = cur->prev_free;
            cur->prev_free->next_free = next;
            pool->available -= avail;
        } else {
            next = (struct NuDynBlk *)((unsigned char *)cur + req + 16u);
            next->next_free = cur->next_free;
            next->prev_free = cur->prev_free;
            cur->next_free->prev_free = next;
            cur->prev_free->next_free = next;
            next->next = cur->next;
            next->prev = cur;
            next->free = 1u;
            cur->next->prev = next;
            next->pool = pool;
            cur->next = next;
            pool->available -= (req + 16u);
        }
        if (cur == start)
            pool->search_ptr = next;
        cur->free = 0u;
        *out = (unsigned int)((unsigned char *)cur + 16u);
        status = 0;
    } else if (suspend != 0u) {
        struct NuDynSusp node;
        struct NuTask *task;

        pool->tasks_waiting++;
        node.link.prev = 0;
        node.link.next = 0;
        node.pool = pool;
        node.req_size = req;
        task = (struct NuTask *)rtos_get_cur_thread();
        node.task = task;
        if (pool->fifo_suspend != 0u) {
            CSC_Place_On_List(&pool->susp_list, &node.link);
        } else {
            node.link.priority = task->priority;
            CSC_Priority_Place_On_List(&pool->susp_list, &node.link);
        }
        rtos_protect(&g_nu_f77c);
        ((struct NuTask *)g_nu_cur_thread)->susp_protect = pool->protect;
        rtos_release_protect(pool->protect);
        Task_Suspend(task, 9u, (unsigned int)nu_cleanup_wait_9e18, (unsigned int)&node, suspend);
        status = node.status;
        *out = (unsigned int)node.ret_ptr;
    } else {
        *out = 0u;
        status = -32;
    }
    rtos_unprotect();
    return status;
}

/* 0x00009E48: free block back to Nucleus dynamic memory pool (DMCE_Deallocate_Memory). */
int Dyn_Deallocate(void *mem)
{
    struct NuDynBlk *hdr = (struct NuDynBlk *)((unsigned char *)mem - 16);
    struct NuDynPool *pool;
    struct NuDynBlk *next;
    struct NuDynBlk *prev;
    struct NuDynBlk *prev_prev;
    unsigned int bsize;
    int coalesce;
    int preempt;
    struct NuDynSusp *waiter;

    rtos_check_stack();
    pool = hdr->pool;
    rtos_protect(pool->protect);
    next = hdr->next;
    prev = next->prev;
    if (prev != hdr || prev != prev->prev->next) {
        rtos_unprotect();
        return -15;
    }
    prev->free = 1u;
    prev_prev = prev->prev;
    coalesce = (next->free != 0u) ? 2 : 0;
    if (prev_prev->free != 0u)
        coalesce++;
    bsize = (unsigned int)next - (unsigned int)prev;
    if (coalesce == 1) {
        pool->available += bsize;
        prev_prev->next = prev->next;
        prev->next->prev = prev_prev;
        pool->search_ptr = prev_prev;
    } else if (coalesce == 0) {
        struct NuDynBlk *head = pool->search_ptr;
        struct NuDynBlk *head_next = head->next_free;

        pool->available = pool->available - 16u + bsize;
        prev->prev_free = head;
        prev->next_free = head_next;
        head_next->prev_free = prev;
        head->next_free = prev;
    } else if (coalesce == 2) {
        struct NuDynBlk *n = prev->next;
        struct NuDynBlk *n_next = n->next_free;
        struct NuDynBlk *n_prev = n->prev_free;
        struct NuDynBlk *nn = n->next;

        pool->available += bsize;
        prev->next_free = n_next;
        prev->prev_free = n_prev;
        prev->next = nn;
        n_prev->next_free = prev;
        n_next->prev_free = prev;
        nn->prev = prev;
        pool->search_ptr = prev;
    } else {
        struct NuDynBlk *n = prev->next;
        struct NuDynBlk *nn = n->next;
        struct NuDynBlk *n_next = n->next_free;
        struct NuDynBlk *n_prev = n->prev_free;

        pool->available += 16u + bsize;
        prev_prev->next = nn;
        nn->prev = prev_prev;
        n_next->prev_free = n_prev;
        n_prev->next_free = n_next;
        pool->search_ptr = prev_prev;
    }

    preempt = 0;
    waiter = (struct NuDynSusp *)pool->susp_list;
    while (waiter != 0) {
        struct NuDynBlk *start = pool->search_ptr;
        struct NuDynBlk *cur = start;
        unsigned int avail = 0u;

        /* Note: ROM compares freed block total size (bsize) instead of waiter->req_size. */
        do {
            avail = (unsigned int)cur->next - (unsigned int)cur - 16u;
            if (bsize <= avail) {
                if (cur->free != 0u) {
                    start = cur;
                    break;
                }
                avail = 0u;
            } else {
                cur = cur->next_free;
            }
        } while (cur != start);
        if (avail < bsize)
            break;
        if (pool->min_alloc + 16u + bsize > avail) {
            struct NuDynBlk *nxt = cur->next_free;

            nxt->prev_free = cur->prev_free;
            cur->prev_free->next_free = nxt;
            if (start == pool->search_ptr)
                pool->search_ptr = nxt;
            pool->available -= avail;
        } else {
            struct NuDynBlk *split = (struct NuDynBlk *)((unsigned char *)cur + bsize + 16u);
            struct NuDynBlk *nxt = cur->next_free;
            struct NuDynBlk *prv = cur->prev_free;
            struct NuDynBlk *cnxt = cur->next;

            split->next_free = nxt;
            split->prev_free = prv;
            split->prev = cur;
            split->next = cnxt;
            split->free = 1u;
            split->pool = pool;
            nxt->prev_free = split;
            prv->next_free = split;
            cnxt->prev = split;
            cur->next = split;
            if (start == pool->search_ptr)
                pool->search_ptr = split;
            pool->available -= (16u + bsize);
        }
        cur->free = 0u;
        pool->tasks_waiting--;
        CSC_Remove_From_List(&pool->susp_list, &waiter->link);
        waiter->ret_ptr = (unsigned char *)cur + 16u;
        waiter->status = 0;
        rtos_protect(&g_nu_f77c);
        preempt |= Task_Resume(waiter->task, 9u);
        rtos_set_protect_ptr(pool->protect);
        rtos_release_protect(&g_nu_f77c);
        waiter = (struct NuDynSusp *)pool->susp_list;
    }
    if (preempt != 0)
        rtos_relinquish();
    rtos_unprotect();
    return 0;
}

/* 0x000176D8: allocate aligned block from Nucleus dynamic pool (DMCE_Allocate_Aligned_Memory). */
int Dyn_Allocate_Aligned(unsigned int *pool_p, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend)
{
    struct NuDynPool *pool = (struct NuDynPool *)pool_p;
    unsigned int req;
    unsigned int al;
    struct NuDynBlk *start;
    struct NuDynBlk *cur;
    unsigned int avail = 0u;
    unsigned int pad = 0u;
    int status;

    rtos_check_stack();
    req = pool->min_alloc;
    if (req <= size)
        req = (size + 3u) & ~3u;
    rtos_protect(pool->protect);
    start = pool->search_ptr;
    al = (align + 3u) & ~3u;
    cur = start;
    do {
        avail = (unsigned int)cur->next - (unsigned int)cur - 16u;
        if (req <= avail) {
            if (cur->free != 0u) {
                unsigned int data = (unsigned int)((unsigned char *)cur + 16u);

                if (data % al == 0u) {
                    pad = 0u;
                } else {
                    pad = ((data + al - 1u) / al) * al - data;
                    if (pad < pool->min_alloc + 32u)
                        pad = ((data + pool->min_alloc + al + 31u) / al) * al - data;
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
        cur = cur->next_free;
    } while (cur != start);

    if (req <= avail) {
        struct NuDynBlk *blk;

        if (pad != 0u) {
            struct NuDynBlk *nxt = cur->next;

            blk = (struct NuDynBlk *)((unsigned char *)cur + pad);
            blk->next = nxt;
            blk->prev = cur;
            blk->pool = pool;
            nxt->prev = blk;
            cur->next = blk;
            pool->available -= 16u;
        } else {
            blk = cur;
        }
        if (pool->min_alloc + 16u + req > avail) {
            pool->available -= avail;
            if (cur == blk) {
                struct NuDynBlk *prv = blk->prev_free;
                struct NuDynBlk *nxt = blk->next_free;

                prv->next_free = nxt;
                nxt->prev_free = prv;
                if (start == blk)
                    pool->search_ptr = nxt;
            }
        } else {
            struct NuDynBlk *cnxt = blk->next;
            struct NuDynBlk *split = (struct NuDynBlk *)((unsigned char *)blk + req + 16u);

            split->next = cnxt;
            split->prev = blk;
            split->free = 1u;
            split->pool = pool;
            cnxt->prev = split;
            blk->next = split;
            pool->available -= (16u + req);
            if (cur == blk) {
                struct NuDynBlk *nxt = blk->next_free;
                struct NuDynBlk *prv = blk->prev_free;

                split->next_free = nxt;
                split->prev_free = prv;
                prv->next_free = split;
                nxt->prev_free = split;
                if (start == blk)
                    pool->search_ptr = split;
            } else {
                struct NuDynBlk *nxt = cur->next_free;

                split->prev_free = cur;
                split->next_free = nxt;
                nxt->prev_free = split;
                cur->next_free = split;
            }
        }
        blk->free = 0u;
        *out = (unsigned int)((unsigned char *)blk + 16u);
        status = 0;
    } else if (suspend != 0u) {
        struct NuDynSusp node;
        struct NuTask *task;

        pool->tasks_waiting++;
        node.link.prev = 0;
        node.link.next = 0;
        node.pool = pool;
        node.req_size = req;
        task = (struct NuTask *)rtos_get_cur_thread();
        node.task = task;
        if (pool->fifo_suspend != 0u) {
            CSC_Place_On_List(&pool->susp_list, &node.link);
        } else {
            node.link.priority = task->priority;
            CSC_Priority_Place_On_List(&pool->susp_list, &node.link);
        }
        rtos_protect(&g_nu_f77c);
        ((struct NuTask *)g_nu_cur_thread)->susp_protect = pool->protect;
        rtos_release_protect(pool->protect);
        Task_Suspend(task, 9u, (unsigned int)nu_cleanup_wait_9e18, (unsigned int)&node, suspend);
        status = node.status;
        *out = (unsigned int)node.ret_ptr;
    } else {
        *out = 0u;
        status = -32;
    }
    rtos_unprotect();
    return status;
}
