#ifndef NUCLEUS_H
#define NUCLEUS_H

/* Nucleus PLUS v1.15 shared types, globals, and prototypes. */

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
extern unsigned int g_nu_fd70, g_nu_fd74, MBD_List_Protect;
extern unsigned int g_nu_fd80, PID_List_Protect, g_nu_fd8c;
extern unsigned int g_nu_fcc8, g_nu_fccc, PMD_List_Protect;
extern unsigned int g_nu_fd90, g_nu_fd94, QUD_List_Protect;
extern unsigned int SMD_Created_Semaphores_List, SMD_List_Protect, SMD_Total_Semaphores;
extern unsigned int DMD_Total_Pools, DMD_Created_Pools_List, DMD_List_Protect;
extern unsigned int ERD_Error_Code;
extern unsigned int g_nu_fda0, EVD_List_Protect, g_nu_fdac;
extern unsigned int g_nu_fdb0, g_nu_fdb4, g_nu_fdb8, HID_History_Protect, g_nu_fdc4;
extern unsigned int g_nu_ee4c[];
extern unsigned int TCD_Total_HISRs, TCD_System_Protect, TCD_HISR_Protect;
extern struct NuNode *TCD_Created_HISRs_List;
extern void *TCD_Current_Thread;
extern unsigned int g_nu_tick_start;
extern unsigned int g_dma_hisr_obj[];
extern unsigned int g_ncs_fe44;
extern unsigned int g_init_array_start;
extern unsigned int g_init_array_end;

/* Port layer (src/nucleus/nucleus_port.S) */
extern unsigned int TCT_Check_Stack(void);
extern void TCT_Protect(void *p);
extern void TCT_Unprotect(void);
extern void TCT_Activate_HISR(void *hisr);
extern unsigned int TMT_Retrieve_Clock(void);
extern unsigned int TCT_Control_Interrupts(unsigned int mask);

/* List helpers (src/nucleus/csc.c) */
void CSC_Place_On_List(struct NuNode **head, struct NuNode *node);
void CSC_Priority_Place_On_List(struct NuNode **head, struct NuNode *node);
void CSC_Remove_From_List(struct NuNode **head, struct NuNode *node);

/* C helpers (src/nucleus/nucleus_helpers.c) */
void run_init_array(void);
void nu_nop(void);
unsigned int nu_elapsed_ticks(void);
void SMC_Cleanup(struct NuWaitNode *n);
void DMC_Cleanup(struct NuWaitNode *n);
unsigned int DMF_Established_Memory_Pools(void);
void *TCC_Current_HISR_Pointer(void);
void nu_set_pair_ee4c(int idx, unsigned int a, unsigned int b);
void dma_hisr_trigger(void);
int IOC_Request_Driver(unsigned int *obj, unsigned int arg);
int IOC_Delete_Driver(unsigned int *drv);
unsigned int IOF_Established_Drivers(void);
void PMC_Cleanup(struct NuWaitNode *n);
void TMC_Stop_Task_Timer(unsigned int *obj);
void ncs_crypto_free(void *p);
int nu_release_sem(void *p);
int nu_obtain_sem(void *p, int val);
int nu_delete_sem_and_free(void *p);
void TCC_Task_Sleep(unsigned int ticks);
int TCC_Suspend_Service(void *task);
int TCC_Delete_HISR(unsigned int *obj);

/* Data initializers and stubs (src/nucleus/nucleus_init.c) */
void IOI_Initialize(void);
void MBI_Initialize(void);
void PII_Initialize(void);
void PMI_Initialize(void);
void QUI_Initialize(void);
void SMI_Initialize(void);
void TMC_Init_Task_Timer(unsigned int *node, unsigned int arg);
void DMI_Initialize(void);
void ERI_Initialize(void);
void EVI_Initialize(void);
void HII_Initialize(void);
int ncs_sha1_init_stub(void *ctx);
int ncs_sha1_update_stub(void *ctx, const void *data, unsigned int len);
int ncs_sha1_final_stub(void *ctx, void *md);
int ncs_sha1_stub(const unsigned char *d, unsigned int n, unsigned char *md);
int ncs_i2d_x509_sig_stub(void *di, unsigned char **pp);
void **ncs_d2i_x509_sig_stub(int a, unsigned char **pp, int len);
int ncs_rand_bytes_stub(unsigned char *buf, int num);
int ncs_bn_recp_ctx_set_stub(void *recp, const void *m, void *ctx);
int ncs_bn_mod_mul_recp_stub(void *r, const void *a, const void *b, void *recp, void *ctx);
unsigned int ncs_obj_nid2obj_stub(int nid);
int ncs_obj_obj2nid_stub(void *obj);
void ncs_err_put_error(int a, int b, int c, int d, unsigned int val);
void ncs_stream_push(struct NcsStream *s);


int IOC_Create_Driver(unsigned char *drv, const char *name, unsigned int assign_fn);
unsigned int IOF_Driver_Pointers(unsigned int *out, unsigned int max);
int DMC_Allocate_Memory(unsigned int *pool_p, unsigned int *out, unsigned int size, unsigned int suspend);
int DMS_Allocate_Aligned_Memory(unsigned int *pool_p, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend);
int DMC_Create_Memory_Pool(unsigned char *pool_p, const unsigned char *name, unsigned int *mem_p, unsigned int size, unsigned int min_alloc, unsigned char suspend_type);
int DMC_Deallocate_Memory(void *mem);
void *Dyn_Reallocate(void *ptr, unsigned int new_size);
int TCC_Create_HISR(unsigned char *hisr, const char *name, unsigned int entry, unsigned int prio, unsigned int stack_addr, unsigned int stack_size);
int TCC_Register_LISR(int vec, unsigned int handler, unsigned int *old_out);
int PMC_Allocate_Partition(unsigned char *pool_p, void **out, int suspend);
int PMC_Deallocate_Partition(void *ptr);
int SMC_Create_Semaphore(unsigned char *sem_p, const char *name, unsigned int init_count, int suspend_type);
int SMC_Delete_Semaphore(unsigned int *sem_p);
int SMC_Obtain_Semaphore(unsigned int *sem_p, unsigned int suspend);
int SMC_Release_Semaphore(unsigned int *sem_p);
int TCC_Create_Task(void *tcb_p, const char *name, void (*entry)(void), unsigned int argc, void *argv, void *stack, unsigned int stack_size, unsigned char prio, unsigned int slice, unsigned char preempt, unsigned char auto_start);
void TMC_Start_Timer(unsigned int *node, unsigned int time);
void rtos_set_idle_cb(void (*cb)(void));
void rtos_set_switch_cb(void (*cb)(void));

#endif /* NUCLEUS_H */
