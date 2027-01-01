/* Nucleus PLUS v1.15 internal declarations. */
#ifndef NU_INTERNAL_H
#define NU_INTERNAL_H

#include "nucleus.h"
#include "pool_table.h"
#include "vic.h"

extern void TCC_Suspend_Task(void *task_p, unsigned int reason, void (*cleanup)(void *), void *info, unsigned int ticks);
extern void TMC_Stop_Timer(struct NuTimer *tmr);
extern void TCT_Build_HISR_Stack(void *hisr);
extern void TCT_Set_Execute_Task(void *hisr);
extern void TMT_Disable_Timer(void);
extern struct NuTask *TCD_Priority_List[];
extern int TCD_Highest_Priority;
extern struct NuTimer *TMD_Active_Timers_List;
extern unsigned int TCD_LISR_Protect;
extern unsigned char TCD_Registered_LISRs[];
extern void (*TCD_LISR_Pointers[])();
extern unsigned int TCD_Total_Tasks;
extern struct NuNode *TCD_Created_Tasks_List;
extern unsigned int TCD_Priority_Groups;
extern unsigned char TCD_Sub_Priority_Groups[];
extern struct NuTask *TCD_Execute_Task;
extern unsigned int TCD_Active_HISR_Heads[];
extern unsigned int TCD_Execute_HISR;
extern unsigned int TCD_Active_HISR_Tails[];
extern unsigned int TCD_Interrupt_Count;
extern unsigned int TCD_Interrupt_Level;
extern unsigned int TCD_Stack_Switched;
extern unsigned int TCD_List_Protect;
extern int startup_get_boot_flag(void);
extern unsigned int vic_get_handler(int vec);
extern void vic_set_handler(int vec, unsigned int h);
extern unsigned char g_dma_hisr_stack[];
extern int nu_alloc_cb_a360(unsigned int handle, void **out, unsigned int size);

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
    void (*entry)(unsigned int argc, void *argv); /* +0x5C */
    unsigned int argc;           /* +0x60 */
    void *argv;                  /* +0x64 */
    void (*cleanup)(void *);     /* +0x68 */
    void *cleanup_info;          /* +0x6C */
    void *susp_protect;          /* +0x70 */
    unsigned int timer_active;   /* +0x74 */
    struct NuTimer timer;        /* +0x78 */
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
extern void TMI_Initialize(void);
extern void Application_Initialize(unsigned int arg);
extern void TMC_Timer_Expiration(void);
extern unsigned int TCD_Unhandled_Interrupt;
extern unsigned int INC_Initialize_State;
extern unsigned int TMD_Timer_State;
extern unsigned int TMD_Time_Slice_State;
extern unsigned int TMD_Time_Slice_Task;
extern unsigned int TMT_Retrieve_TS_Task(void);
extern void TCT_Schedule(void);
extern void TCT_Signal_Exit(void);
extern void *TCC_Current_Task_Pointer(void);
extern struct NuDynPool *g_nu_pool_ptrs[];
extern unsigned int DMF_Memory_Pool_Pointers(void **out, unsigned int max);
extern int TCC_Resume_Task(void *task, unsigned char reason);
extern void TCT_Control_To_System(void);
extern void TCT_Unprotect_Specific(void *p);
extern void TCT_Set_Current_Protect(void *p);
extern void *TCT_Current_Thread(void);
extern unsigned int TMD_Active_List_Busy;
extern unsigned int TMD_Timer_Start;
extern void TMT_Enable_Timer(unsigned int ticks);
extern unsigned int TMT_Read_Timer(void);
extern void TMT_Adjust_Timer(unsigned int val);
extern unsigned char TCD_Lowest_Set_Bit[];
extern void TCT_Build_Task_Stack(void *task);
extern void TCT_Build_Signal_Frame(void *task);
extern void TCT_Schedule_Protected(void);
extern void TCT_HISR_Shell(void);
extern void TMT_Timer_Interrupt(void);
extern void TCT_Protect_Switch(void *task);
extern struct NuNode *TMD_Created_Timers_List;
extern unsigned int TMD_Created_List_Protect;
extern unsigned int TMD_HISR[];
extern unsigned int TMD_Timer;
extern unsigned int TMD_Total_Timers;
extern unsigned int TMD_System_Clock;
extern unsigned char TMD_HISR_Priority;
extern void *TMD_HISR_Stack_Ptr;
extern unsigned int TMD_Time_Slice;
extern unsigned int TMD_HISR_Stack_Size;
extern void TMC_Timer_HISR(void);
extern void TCC_Time_Slice(unsigned char *task_p);
extern void TCC_Task_Timeout(unsigned char *task_p);
void TCI_Initialize(void);
void INC_Initialize(unsigned int arg);
void TCC_Dispatch_LISR(unsigned int irq);
void TCC_Task_Shell(void);
void TCC_Signal_Shell(void);

#endif
