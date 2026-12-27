/* Clean-room Nucleus PLUS v1.15 internal declarations. */
#ifndef NU_INTERNAL_H
#define NU_INTERNAL_H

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
extern int Sem_Obtain(unsigned int *sem_p, unsigned int suspend);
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

extern const char *nucleus_banner_ref(void);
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
extern int sys_create_mem_pools(void *p);
extern unsigned int g_nu_tick_start;
extern unsigned int fatal_set_hook0(unsigned int val);
extern unsigned int fatal_set_mode(unsigned int val);
extern void boot_stage1_init(void);
extern int Task_Create(void *tcb, const char *name, void (*entry)(void),
                       unsigned int argc, void *argv, void *stack,
                       unsigned int stack_size, unsigned int prio,
                       unsigned int slice, unsigned int preempt, unsigned int auto_start);
extern int Task_Resume(void *task, unsigned char reason);
extern void rtos_relinquish(void);
extern void rtos_release_protect(void *p);
extern void rtos_set_protect_ptr(void *p);
extern void *rtos_get_cur_thread(void);
extern unsigned int g_nu_fd48;
extern unsigned int g_nu_fcec;
extern void rtos_start_timer(unsigned int ticks);
extern int Timer_Insert(unsigned int *tmr, unsigned int time);
extern unsigned int g_nu_f720;
extern unsigned int g_nu_f724;
extern unsigned int g_nu_f728;
extern unsigned int rtos_get_timer_val(void);
extern void rtos_update_timer_min(unsigned int val);
extern unsigned char g_nu_prio_lut_8168[];
extern void rtos_build_task_frame(void *task);
extern void rtos_force_protect(void *task);
extern void thunk_172d4(void *tmr, int timeout);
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
extern void Task_Time_Slice(unsigned char *task_p);
extern void Task_Timeout(unsigned char *task_p);
extern int Hisr_Create(unsigned char *hisr, const char *name, unsigned int entry,
                       unsigned int prio, unsigned int stack_addr, unsigned int stack_size);

#endif
