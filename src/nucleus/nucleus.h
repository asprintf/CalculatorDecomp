#ifndef NUCLEUS_H
#define NUCLEUS_H

/* Nucleus PLUS v1.15 types, globals and functions. */

struct NuTask;

struct NuNode {
    struct NuNode *prev;
    struct NuNode *next;
    unsigned char priority;
};

/* A running timer. */
struct NuTimer {
    unsigned int type;         /* +0x00 (1 = application timer, else task timer) */
    unsigned int remaining;    /* +0x04 (ticks after the previous entry) */
    void *info;                /* +0x08 */
    struct NuTimer *next;      /* +0x0C */
    struct NuTimer *prev;      /* +0x10 */
};

/* A timer that calls a function. */
struct NuAppTimer {
    struct NuNode created;         /* +0x00 (12 B w/ trailing pad) */
    unsigned int id;               /* +0x0C */
    char name[8];                  /* +0x10 */
    void (*routine)(unsigned int); /* +0x18 */
    unsigned int expiration_id;    /* +0x1C */
    unsigned char enabled;         /* +0x20 */
    unsigned char pad_21[3];       /* +0x21 */
    unsigned int expirations;      /* +0x24 */
    unsigned int initial_time;     /* +0x28 */
    unsigned int resched_time;     /* +0x2C */
    struct NuTimer timer;          /* +0x30 */
};

/* Globals (addresses in decomp/data_syms.tsv) */
extern unsigned int IOD_List_Protect, IOD_Total_Drivers;
extern struct NuNode *IOD_Created_Drivers_List;
extern struct NuNode *MBD_Created_Mailboxes_List;
extern unsigned int MBD_Total_Mailboxes, MBD_List_Protect;
extern struct NuNode *PID_Created_Pipes_List;
extern unsigned int PID_List_Protect, PID_Total_Pipes;
extern struct NuNode *PMD_Created_Pools_List;
extern unsigned int PMD_Total_Pools, PMD_List_Protect;
extern struct NuNode *QUD_Created_Queues_List;
extern unsigned int QUD_Total_Queues, QUD_List_Protect;
extern struct NuNode *SMD_Created_Semaphores_List;
extern unsigned int SMD_List_Protect, SMD_Total_Semaphores;
extern struct NuNode *DMD_Created_Pools_List;
extern unsigned int DMD_Total_Pools, DMD_List_Protect;
extern unsigned int ERD_Error_Code;
extern unsigned int EVD_Total_Event_Groups, EVD_List_Protect;
extern struct NuNode *EVD_Created_Event_Groups_List;
extern unsigned int HID_Entry_Count, HID_History_Enable, HID_Write_Index, HID_History_Protect, HID_Read_Index;
extern unsigned int TCD_Total_HISRs, TCD_System_Protect, TCD_HISR_Protect;
extern struct NuNode *TCD_Created_HISRs_List;
extern struct NuTask *TCD_Current_Thread;
extern unsigned int g_nu_tick_start;
extern unsigned int g_dma_hisr_obj[];
extern unsigned int g_init_array_start;
extern unsigned int g_init_array_end;

/* Nucleus I/O driver control block (created by IOC_Create_Driver). */
struct NuDriver {
    struct NuNode created;       /* +0x00 */
    unsigned int pad_0c[2];      /* +0x0C */
    char name[8];                /* +0x14 */
    void *info;                  /* +0x1C: free for the driver's own use */
    unsigned int id;             /* +0x20: "IODR" while registered */
    void (*entry)();             /* +0x24 */
};

void SMC_Cleanup(void *info);
int SMC_Release_Semaphore(void *sem_p);
int SMC_Create_Semaphore(void *sem_p, const char *name, unsigned int init_count, int suspend_type);
int SMC_Obtain_Semaphore(void *sem_p, unsigned int suspend);
int SMC_Delete_Semaphore(void *sem_p);
void DMC_Cleanup(void *info);
int DMC_Deallocate_Memory(void *mem);
int DMC_Create_Memory_Pool(void *pool_p, const char *name, void *mem_p, unsigned int size, unsigned int min_alloc, unsigned char suspend_type);
int DMC_Delete_Memory_Pool(void *pool_p);
unsigned int DMC_Memory_Block_Size(void *mem);
int DMC_Resize_Memory(void *mem, unsigned int size);
int DMC_Allocate_Memory(void *pool_p, void **out, unsigned int size, unsigned int suspend);
void CSC_Place_On_List(struct NuNode **head, struct NuNode *node);
void CSC_Priority_Place_On_List(struct NuNode **head, struct NuNode *node);
void CSC_Remove_From_List(struct NuNode **head, struct NuNode *node);
unsigned int DMF_Established_Memory_Pools(void);
int DMF_Memory_Pool_Information(unsigned char *pool_p, char *name, void **start_addr, unsigned int *pool_size, unsigned int *min_alloc, unsigned int *available, unsigned char *suspend_type, unsigned int *tasks_waiting, void **first_task);
void *TCC_Current_HISR_Pointer(void);
int TCC_Register_LISR(int vec, void (*handler)(), void (**old_out)());
void TCC_Task_Sleep(unsigned int ticks);
int TCC_Suspend_Service(void *task);
int TCC_Delete_HISR(void *hisr_p);
int TCC_Create_HISR(void *hisr, const char *name, void (*entry)(), unsigned int prio, void *stack_addr, unsigned int stack_size);
int TCC_Create_Task(void *tcb_p, const char *name, void (*entry)(), unsigned int argc, void *argv, void *stack, unsigned int stack_size, unsigned char prio, unsigned int slice, unsigned char preempt, unsigned char auto_start);
int TCC_Reset_Task(void *task_p, unsigned int argc, void *argv);
int TCC_Terminate_Task(unsigned char *task_p);
int TCC_Delete_Task(void *task_p);
void TCC_Relinquish(void);
int TCC_Resume_Service(void *task);
void rtos_set_idle_cb(void (*cb)(void));
void rtos_set_switch_cb(void (*cb)(void));
unsigned int TCT_Control_Interrupts(unsigned int mask);
unsigned int TCT_Check_Stack(void);
void TCT_Protect(void *p);
void TCT_Unprotect(void);
void TCT_Activate_HISR(void *hisr);
unsigned int TMT_Retrieve_Clock(void);
int IOC_Request_Driver(struct NuDriver *drv, void *req);
int IOC_Delete_Driver(struct NuDriver *drv);
int IOC_Create_Driver(struct NuDriver *drv, const char *name, void (*entry)());
int IOC_Suspend_Driver(void (*cleanup)(void *), void *info, unsigned int ticks);
int IOC_Resume_Driver(void *task);
unsigned int IOF_Established_Drivers(void);
unsigned int IOF_Driver_Pointers(struct NuDriver **out, unsigned int max);
void IOI_Initialize(void);
void MBI_Initialize(void);
void PII_Initialize(void);
void PMC_Cleanup(void *info);
int PMC_Create_Partition_Pool(unsigned char *pool_p, const char *name, void *start_addr, unsigned int pool_size, unsigned int part_size, unsigned char suspend_type);
int PMC_Delete_Partition_Pool(unsigned char *pool_p);
int PMC_Deallocate_Partition(void *ptr);
int PMC_Allocate_Partition(unsigned char *pool_p, void **out, int suspend);
void PMI_Initialize(void);
void QUI_Initialize(void);
void SMI_Initialize(void);
void TMC_Init_Task_Timer(struct NuTimer *tmr, void *task);
void TMC_Stop_Task_Timer(struct NuTimer *tmr);
void TMC_Start_Task_Timer(struct NuTimer *tmr, unsigned int time);
void TMC_Start_Timer(struct NuTimer *tmr, unsigned int time);
int DMS_Allocate_Aligned_Memory(void *pool_p, void **out, unsigned int size, unsigned int align, unsigned int suspend);
void DMI_Initialize(void);
void ERI_Initialize(void);
void EVI_Initialize(void);
void HII_Initialize(void);

#endif /* NUCLEUS_H */
