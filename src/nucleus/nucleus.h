#ifndef NUCLEUS_H
#define NUCLEUS_H

/* Clean-room Nucleus PLUS v1.15 shared types, globals, and prototypes. */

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
};

/* Globals (addresses in decomp/data_syms.tsv) */
extern unsigned int g_nu_fcb8, g_nu_fcc0;
extern void *g_nu_fcc4;
extern unsigned int g_nu_fd70, g_nu_fd74, g_nu_fd78;
extern unsigned int g_nu_fd80, g_nu_fd84, g_nu_fd8c;
extern unsigned int g_nu_fcc8, g_nu_fccc, g_nu_fcd0;
extern unsigned int g_nu_fd90, g_nu_fd94, g_nu_fd98;
extern unsigned int g_nu_f710, g_nu_f714, g_nu_f71c;
extern unsigned int g_nu_f720, g_nu_f724, g_nu_f728;
extern unsigned int g_nu_f70c;
extern unsigned int g_nu_fda0, g_nu_fda4, g_nu_fdac;
extern unsigned int g_nu_fdb0, g_nu_fdb4, g_nu_fdb8, g_nu_fdbc, g_nu_fdc4;
extern unsigned int g_nu_ee4c[];
extern unsigned int g_nu_f778, g_nu_f77c, g_nu_f788;
extern struct NuNode *g_nu_fb94;
extern void *g_nu_cur_thread;
extern unsigned int g_nu_tick_start;
extern unsigned int g_dma_hisr_obj[];
extern unsigned int g_ncs_fe44;
extern unsigned int g_init_array_start;
extern unsigned int g_init_array_end;

/* Port layer (src/nucleus/nucleus_port.S) */
extern void rtos_check_stack(void);
extern void rtos_protect(void *p);
extern void rtos_unprotect(void);
extern void rtos_activate_hisr(void *hisr);
extern unsigned int rtos_get_clock(void);
extern unsigned int rtos_control_interrupts(unsigned int mask);

/* List helpers (src/nucleus/csc.c) */
void CSC_Place_On_List(struct NuNode **head, struct NuNode *node);
void CSC_Priority_Place_On_List(struct NuNode **head, struct NuNode *node);
void CSC_Remove_From_List(struct NuNode **head, struct NuNode *node);

/* C helpers (src/nucleus/nucleus_helpers.c) */
void run_init_array(void);
void nu_nop_9684(void);
unsigned int nu_elapsed_ticks(void);
void nu_cleanup_wait_988c(struct NuWaitNode *n);
void nu_cleanup_wait_9e18(struct NuWaitNode *n);
unsigned int nu_check_stack_get_f720(void);
void *nu_current_hisr(void);
void nu_set_pair_ee4c(int idx, unsigned int a, unsigned int b);
void dma_hisr_trigger(void);
int nu_invoke_cb_16aa0(unsigned int *obj, unsigned int arg);
int nu_delete_driver_16bbc(unsigned int *drv);
unsigned int nu_check_stack_get_fcc0(void);
void nu_cleanup_wait_16db0(struct NuWaitNode *n);
void nu_call_17240_if_linked(unsigned int *obj);
void ncs_crypto_free(void *p);
int nu_wrap_98b4(void *p);
int nu_wrap_99fc(void *p, int val);
int nu_wrap_9ad0_free(void *p);
void nu_sleep_task(unsigned int ticks);
int nu_terminate_task(void *task);
int nu_delete_obj_b478(unsigned int *obj);

/* Data initializers and stubs (src/nucleus/nucleus_init.c) */
void nu_init_16d2c(void);
void nu_init_16d58(void);
void nu_init_16d84(void);
void nu_init_17198(void);
void nu_init_171c4(void);
void nu_init_171fc(void);
void nu_list_node_init(unsigned int *node, unsigned int arg);
void nu_init_179e0(void);
void nu_init_17a0c(void);
void nu_init_17a20(void);
void nu_init_17a4c(void);
int ncs_sha1_init_stub(void *ctx);
int ncs_sha1_update_stub(void *ctx, const void *data, unsigned int len);
int ncs_sha1_final_stub(void *ctx, void *md);
int ncs_sha1_stub(const unsigned char *d, unsigned int n, unsigned char *md);
int ncs_i2d_x509_sig_stub(void *di, unsigned char **pp);
void **ncs_d2i_x509_sig_stub(int a, unsigned char **pp, int len);
int ncs_rand_bytes_stub(unsigned char *buf, int num);
int ncs_bn_recp_ctx_set_stub(void);
int ncs_bn_mod_mul_recp_stub(void);
unsigned int ncs_obj_nid2obj_stub(int nid);
int ncs_obj_obj2nid_stub(void *obj);
void ncs_err_put_error(int a, int b, int c, int d, unsigned int val);
void ncs_stream_push(struct NcsStream *s);

#endif /* NUCLEUS_H */
