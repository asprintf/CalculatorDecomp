/* Nucleus PLUS v1.15 internal declarations. */
#ifndef NU_INTERNAL_H
#define NU_INTERNAL_H

#include "nucleus.h"
#include "vic.h"

extern void TCC_Suspend_Task(void *task, unsigned int reason, unsigned int a, unsigned int b, unsigned int ticks);
extern int DMC_Deallocate_Memory(void *p);
extern void TMC_Stop_Timer(unsigned int *tmr);
extern void *ncs_crypto_malloc(unsigned int size);
extern void *memcpy(void *dst, const void *src, unsigned int n);
extern unsigned int IOF_Established_Drivers(void);
extern int IOC_Request_Driver(unsigned int *obj, unsigned int arg);
extern void TCT_Build_HISR_Stack(void *hisr);
extern void TCT_Set_Execute_Task(void *hisr);
extern void TMT_Disable_Timer(void);
extern int SMC_Release_Semaphore();
extern int SMC_Obtain_Semaphore(unsigned int *sem_p, unsigned int suspend);
extern int SMC_Delete_Semaphore();
extern unsigned int g_nu_f794[];
extern int g_nu_fc4c;
extern struct NuTimer *g_nu_fd50;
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
extern unsigned char g_dma_hisr_stack[];
extern unsigned int *g_ncs_fe40;
extern void dma_irq_dispatch(void);
extern void dma_hisr_trigger(void);
extern unsigned char g_ncs_init_f6e0;
extern unsigned int g_ncs_sem1_fdf0[];
extern unsigned char g_ncs_sem2_fe18[];
extern unsigned int g_ncs_sem3_fdc8[];
extern void *memset(void *dst, int val, unsigned int n);
extern int nu_alloc_cb_a360(unsigned int handle, void **out, unsigned int size);
extern void BN_CTX_init(void *p);
extern void BN_MONT_CTX_init(unsigned char *p);

/* Nucleus PLUS v1.15 internal structs (offsets verified from ROM). */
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
    void *start_addr;            /* +0x18 */
    unsigned int pool_size;      /* +0x1C */
    unsigned int part_size;      /* +0x20 */
    unsigned int available;      /* +0x24 */
    unsigned int allocated;      /* +0x28 */
    void *available_list;        /* +0x2C */
    unsigned char fifo_suspend;  /* +0x30 */
    unsigned char pad_31[3];     /* +0x31 */
    unsigned int tasks_waiting;  /* +0x34 */
    struct NuNode *susp_list;    /* +0x38 */
};

struct NuPartHdr {
    struct NuPartHdr *next;      /* +0x00 */
    struct NuPartPool *pool;     /* +0x04 */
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
    void *cur_protect;           /* +0x38 */
    void *saved_stack_ptr;       /* +0x3C */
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
    unsigned int signals;        /* +0x8C */
    unsigned int enabled_signals;/* +0x90 */
    void (*signal_handler)(unsigned int); /* +0x94 */
};

struct NuHisr {
    struct NuNode created;       /* +0x00 (12 B w/ trailing pad) */
    unsigned int id;             /* +0x0C ("HISR") */
    char name[8];                /* +0x10 */
    unsigned char pad_18[2];     /* +0x18 */
    unsigned char priority;      /* +0x1A */
    unsigned char pad_1b;        /* +0x1B */
    unsigned int scheduled;      /* +0x1C */
    unsigned int cur_slice;      /* +0x20 */
    void *stack_start;           /* +0x24 */
    void *stack_end;             /* +0x28 */
    void *stack_ptr;             /* +0x2C */
    unsigned int stack_size;     /* +0x30 */
    unsigned int stack_min;      /* +0x34 */
    void *cur_protect;           /* +0x38 */
    struct NuHisr *active_next;  /* +0x3C */
    unsigned int activations;    /* +0x40 */
    void (*entry)(void);         /* +0x44 */
};

#include "fatal_err.h"

extern const char *RLC_Release_Information(void);
extern int DMC_Allocate_Memory(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int suspend);
extern int DMS_Allocate_Aligned_Memory(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend);
extern void TMI_Initialize(void);
extern void Application_Initialize(unsigned int arg);
extern void TMC_Timer_Expiration(void);
extern unsigned int TCD_System_Protect;
extern unsigned int g_nu_f784;
extern unsigned int g_nu_fc68;
extern unsigned int g_nu_fcb4;
extern unsigned int g_nu_fd68;
extern unsigned int g_nu_fcd8;
extern unsigned int g_nu_fd54;
extern void zero_u32_array(unsigned int *dst, unsigned int n);
extern void IOI_Initialize(void);
extern void MBI_Initialize(void);
extern void PII_Initialize(void);
extern void PMI_Initialize(void);
extern void QUI_Initialize(void);
extern void SMI_Initialize(void);
extern void DMI_Initialize(void);
extern void ERI_Initialize(void);
extern void EVI_Initialize(void);
extern void HII_Initialize(void);
extern unsigned int TMT_Retrieve_TS_Task(void);
extern void TCT_Schedule(void);
extern void TCT_Signal_Exit(void);
extern void *TCC_Current_Task_Pointer(void);
extern struct NuDynPool *g_nu_pool_ptrs[];
extern unsigned int DMF_Memory_Pool_Pointers(unsigned int *out, unsigned int max);
extern int sys_create_mem_pools(void *p);
extern unsigned int g_nu_tick_start;
extern void boot_stage1_init(void);
extern int TCC_Create_Task(void *tcb, const char *name, void (*entry)(void),
                       unsigned int argc, void *argv, void *stack,
                       unsigned int stack_size, unsigned char prio,
                       unsigned int slice, unsigned char preempt, unsigned char auto_start);
extern int TCC_Resume_Task(void *task, unsigned char reason);
extern void TCT_Control_To_System(void);
extern void TCT_Unprotect_Specific(void *p);
extern void TCT_Set_Current_Protect(void *p);
extern void *TCT_Current_Thread(void);
extern unsigned int g_nu_fd48;
extern unsigned int g_nu_fcec;
extern void TMT_Enable_Timer(unsigned int ticks);
extern unsigned int DMD_Total_Pools;
extern unsigned int DMD_Created_Pools_List;
extern unsigned int DMD_List_Protect;
extern unsigned int TMT_Read_Timer(void);
extern void TMT_Adjust_Timer(unsigned int val);
extern unsigned char g_nu_prio_lut_8168[];
extern void TCT_Build_Task_Stack(void *task);
extern void TCT_Protect_Switch(void *task);
extern void thunk_tmc_start_timer(unsigned int *node, unsigned int time);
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
extern void TMC_Timer_HISR(void);
extern void TCC_Time_Slice(unsigned char *task_p);
extern void TCC_Task_Timeout(unsigned char *task_p);
extern int TCC_Create_HISR(unsigned char *hisr, const char *name, unsigned int entry,
                       unsigned int prio, unsigned int stack_addr, unsigned int stack_size);

#endif
