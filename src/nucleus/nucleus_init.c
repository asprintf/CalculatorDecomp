/* CFLAGS: -O2 -fno-schedule-insns */
/* Nucleus PLUS v1.15 data initializers, stubs, and small helpers (0x00016D2C..0x0001C74C). */

#include "nucleus.h"

/* 0x00016D2C: initialize I/O driver manager list and protect state. */
void IOI_Initialize(void)
{
    IOD_List_Protect = 0;
    IOD_Created_Drivers_List = 0;
    IOD_Total_Drivers = 0;
}

/* 0x00016D58: initialize mailbox list and protect state. */
void MBI_Initialize(void)
{
    MBD_List_Protect = 0;
    g_nu_fd70 = 0;
    g_nu_fd74 = 0;
}

/* 0x00016D84: initialize pipe list and protect state. */
void PII_Initialize(void)
{
    PID_List_Protect = 0;
    g_nu_fd80 = 0;
    g_nu_fd8c = 0;
}

/* 0x00017198: initialize partition memory pool list and protect state. */
void PMI_Initialize(void)
{
    PMD_List_Protect = 0;
    g_nu_fccc = 0;
    g_nu_fcc8 = 0;
}

/* 0x000171C4: initialize queue list and protect state. */
void QUI_Initialize(void)
{
    QUD_List_Protect = 0;
    g_nu_fd90 = 0;
    g_nu_fd94 = 0;
}

/* 0x000171FC: initialize semaphore list and protect state. */
void SMI_Initialize(void)
{
    SMD_List_Protect = 0;
    SMD_Created_Semaphores_List = 0;
    SMD_Total_Semaphores = 0;
}

/* 0x00017228: initialize task timer control node. */
void TMC_Init_Task_Timer(unsigned int *node, unsigned int arg)
{
    node[4] = 0;
    node[2] = arg;
    node[0] = 0;
    node[3] = 0;
}

/* 0x000179E0: initialize dynamic memory pool list and protect state. */
void DMI_Initialize(void)
{
    DMD_List_Protect = 0;
    DMD_Created_Pools_List = 0;
    DMD_Total_Pools = 0;
}

/* 0x00017A0C: clear Nucleus system error code. */
void ERI_Initialize(void)
{
    ERD_Error_Code = 0;
}

/* 0x00017A20: initialize event flag group list and protect state. */
void EVI_Initialize(void)
{
    EVD_List_Protect = 0;
    g_nu_fdac = 0;
    g_nu_fda0 = 0;
}

/* 0x00017A4C: initialize history logging state and protect control. */
void HII_Initialize(void)
{
    HID_History_Protect = 0;
    g_nu_fdb4 = 0;
    g_nu_fdb8 = 0;
    g_nu_fdc4 = 0;
    g_nu_fdb0 = 0;
}

/* 0x00018368..0x00018404: unused OpenSSL/crypto stubs returning 0. */
int ncs_sha1_init_stub(void *ctx) { (void)ctx; return 0; }
int ncs_sha1_update_stub(void *ctx, const void *data, unsigned int len) { (void)ctx; (void)data; (void)len; return 0; }
int ncs_sha1_final_stub(void *ctx, void *md) { (void)ctx; (void)md; return 0; }
int ncs_sha1_stub(const unsigned char *d, unsigned int n, unsigned char *md) { (void)d; (void)n; (void)md; return 0; }
int ncs_i2d_x509_sig_stub(void *di, unsigned char **pp) { (void)di; (void)pp; return 0; }
void **ncs_d2i_x509_sig_stub(int a, unsigned char **pp, int len) { (void)a; (void)pp; (void)len; return 0; }
int ncs_rand_bytes_stub(unsigned char *buf, int num) { (void)buf; (void)num; return 0; }
/* Kept out of ncs_bn.c: its callers would drop calls to empty functions in the same file. */
void ncs_bn_recp_ctx_init_nop(void *recp) { (void)recp; }
void ncs_bn_recp_ctx_free_nop(void *recp) { (void)recp; }
int ncs_bn_recp_ctx_set_stub(void *recp, const void *m, void *ctx) { (void)recp; (void)m; (void)ctx; return 0; }
int ncs_bn_mod_mul_recp_stub(void *r, const void *a, const void *b, void *recp, void *ctx)
{
    (void)r; (void)a; (void)b; (void)recp; (void)ctx;
    return 0;
}
unsigned int ncs_obj_nid2obj_stub(int nid) { (void)nid; return 0; }
int ncs_obj_obj2nid_stub(void *obj) { (void)obj; return 0; }

/* 0x0001A81C: record last NCS/OpenSSL error code into g_ncs_fe44. */
void ncs_err_put_error(int a, int b, int c, int d, unsigned int val)
{
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    g_ncs_fe44 = val;
}

/* 0x000171F0: return pointer to Nucleus PLUS banner string. */
const char *RLC_Release_Information(void)
{
    return (const char *)0x00022248u;
}
