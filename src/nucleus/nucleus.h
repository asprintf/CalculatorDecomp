#ifndef NUCLEUS_H
#define NUCLEUS_H

/* Nucleus PLUS v1.15 types, globals and functions. */

struct NuNode {
    struct NuNode *prev;
    struct NuNode *next;
    unsigned char priority;
};

struct NuWaitNode {
    unsigned int pad[3];
    unsigned char *owner;
    unsigned int field_10;
    int status_14;
    unsigned int field_18;
    int status_1c;
};

struct NcsStream {
    unsigned int val;        /* +0x000 */
    unsigned int pad[161];   /* +0x004..0x287 */
    int count;               /* +0x288 */
    unsigned int hist[12];   /* +0x28C..0x2BB */
    unsigned int overflow;   /* +0x2BC */
};

/* Globals (addresses in decomp/data_syms.tsv) */
extern unsigned int IOD_List_Protect, IOD_Total_Drivers;
extern void *IOD_Created_Drivers_List;
extern unsigned int MBD_Created_Mailboxes_List, MBD_Total_Mailboxes, MBD_List_Protect;
extern unsigned int PID_Created_Pipes_List, PID_List_Protect, PID_Total_Pipes;
extern unsigned int PMD_Total_Pools, PMD_Created_Pools_List, PMD_List_Protect;
extern unsigned int QUD_Created_Queues_List, QUD_Total_Queues, QUD_List_Protect;
extern unsigned int SMD_Created_Semaphores_List, SMD_List_Protect, SMD_Total_Semaphores;
extern unsigned int DMD_Total_Pools, DMD_Created_Pools_List, DMD_List_Protect;
extern unsigned int ERD_Error_Code;
extern unsigned int EVD_Total_Event_Groups, EVD_List_Protect, EVD_Created_Event_Groups_List;
extern unsigned int HID_Entry_Count, HID_History_Enable, HID_Write_Index, HID_History_Protect, HID_Read_Index;
extern unsigned int g_dma_callbacks[];
extern unsigned int TCD_Total_HISRs, TCD_System_Protect, TCD_HISR_Protect;
extern struct NuNode *TCD_Created_HISRs_List;
extern void *TCD_Current_Thread;
extern unsigned int g_nu_tick_start;
extern unsigned int g_dma_hisr_obj[];
extern unsigned int g_init_array_start;
extern unsigned int g_init_array_end;

void SMC_Cleanup(struct NuWaitNode *n);
int SMC_Release_Semaphore(unsigned int *sem_p);
int SMC_Create_Semaphore(unsigned char *sem_p, const char *name, unsigned int init_count, int suspend_type);
int SMC_Obtain_Semaphore(unsigned int *sem_p, unsigned int suspend);
int SMC_Delete_Semaphore(unsigned int *sem_p);
void DMC_Cleanup(struct NuWaitNode *n);
int DMC_Deallocate_Memory(void *mem);
int DMC_Create_Memory_Pool(unsigned char *pool_p, const unsigned char *name, unsigned int *mem_p, unsigned int size, unsigned int min_alloc, unsigned char suspend_type);
int DMC_Allocate_Memory(unsigned int *pool_p, unsigned int *out, unsigned int size, unsigned int suspend);
void CSC_Place_On_List(struct NuNode **head, struct NuNode *node);
void CSC_Priority_Place_On_List(struct NuNode **head, struct NuNode *node);
void CSC_Remove_From_List(struct NuNode **head, struct NuNode *node);
unsigned int DMF_Established_Memory_Pools(void);
void *TCC_Current_HISR_Pointer(void);
int TCC_Register_LISR(int vec, unsigned int handler, unsigned int *old_out);
void TCC_Task_Sleep(unsigned int ticks);
int TCC_Suspend_Service(void *task);
int TCC_Delete_HISR(unsigned int *obj);
int TCC_Create_HISR(unsigned char *hisr, const char *name, unsigned int entry, unsigned int prio, unsigned int stack_addr, unsigned int stack_size);
int TCC_Create_Task(void *tcb_p, const char *name, void (*entry)(void), unsigned int argc, void *argv, void *stack, unsigned int stack_size, unsigned char prio, unsigned int slice, unsigned char preempt, unsigned char auto_start);
void rtos_set_idle_cb(void (*cb)(void));
void rtos_set_switch_cb(void (*cb)(void));
unsigned int TCT_Control_Interrupts(unsigned int mask);
unsigned int TCT_Check_Stack(void);
void TCT_Protect(void *p);
void TCT_Unprotect(void);
void TCT_Activate_HISR(void *hisr);
unsigned int TMT_Retrieve_Clock(void);
int IOC_Request_Driver(unsigned int *obj, unsigned int arg);
int IOC_Delete_Driver(unsigned int *drv);
int IOC_Create_Driver(unsigned char *drv, const char *name, unsigned int assign_fn);
unsigned int IOF_Established_Drivers(void);
unsigned int IOF_Driver_Pointers(unsigned int *out, unsigned int max);
void IOI_Initialize(void);
void MBI_Initialize(void);
void PII_Initialize(void);
void PMC_Cleanup(struct NuWaitNode *n);
int PMC_Deallocate_Partition(void *ptr);
int PMC_Allocate_Partition(unsigned char *pool_p, void **out, int suspend);
void PMI_Initialize(void);
void QUI_Initialize(void);
void SMI_Initialize(void);
void TMC_Init_Task_Timer(unsigned int *node, unsigned int arg);
void TMC_Stop_Task_Timer(unsigned int *obj);
void TMC_Start_Timer(unsigned int *node, unsigned int time);
int DMS_Allocate_Aligned_Memory(unsigned int *pool_p, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend);
void DMI_Initialize(void);
void ERI_Initialize(void);
void EVI_Initialize(void);
void HII_Initialize(void);

#endif /* NUCLEUS_H */
