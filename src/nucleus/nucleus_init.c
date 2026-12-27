/* CFLAGS: -O2 -fno-schedule-insns */
/* Nucleus PLUS v1.15 data initializers, stubs, and small helpers (0x00016D2C..0x0001C74C). */

#include "nucleus.h"

void IOI_Initialize(void)
{
    g_nu_fcb8 = 0;
    g_nu_fcc4 = 0;
    g_nu_fcc0 = 0;
}

void MBI_Initialize(void)
{
    g_nu_fd78 = 0;
    g_nu_fd70 = 0;
    g_nu_fd74 = 0;
}

void PII_Initialize(void)
{
    g_nu_fd84 = 0;
    g_nu_fd80 = 0;
    g_nu_fd8c = 0;
}

void PMI_Initialize(void)
{
    g_nu_fcd0 = 0;
    g_nu_fccc = 0;
    g_nu_fcc8 = 0;
}

void QUI_Initialize(void)
{
    g_nu_fd98 = 0;
    g_nu_fd90 = 0;
    g_nu_fd94 = 0;
}

void SMI_Initialize(void)
{
    g_nu_f714 = 0;
    g_nu_f710 = 0;
    g_nu_f71c = 0;
}

void TMC_Init_Task_Timer(unsigned int *node, unsigned int arg)
{
    node[4] = 0;
    node[2] = arg;
    node[0] = 0;
    node[3] = 0;
}

void DMI_Initialize(void)
{
    g_nu_f728 = 0;
    g_nu_f724 = 0;
    g_nu_f720 = 0;
}

void ERI_Initialize(void)
{
    g_nu_f70c = 0;
}

void EVI_Initialize(void)
{
    g_nu_fda4 = 0;
    g_nu_fdac = 0;
    g_nu_fda0 = 0;
}

void HII_Initialize(void)
{
    g_nu_fdbc = 0;
    g_nu_fdb4 = 0;
    g_nu_fdb8 = 0;
    g_nu_fdc4 = 0;
    g_nu_fdb0 = 0;
}

int ncs_sha1_init_stub(void *ctx) { (void)ctx; return 0; }
int ncs_sha1_update_stub(void *ctx, const void *data, unsigned int len) { (void)ctx; (void)data; (void)len; return 0; }
int ncs_sha1_final_stub(void *ctx, void *md) { (void)ctx; (void)md; return 0; }
int ncs_sha1_stub(const unsigned char *d, unsigned int n, unsigned char *md) { (void)d; (void)n; (void)md; return 0; }
int ncs_i2d_x509_sig_stub(void *di, unsigned char **pp) { (void)di; (void)pp; return 0; }
void **ncs_d2i_x509_sig_stub(int a, unsigned char **pp, int len) { (void)a; (void)pp; (void)len; return 0; }
int ncs_rand_bytes_stub(unsigned char *buf, int num) { (void)buf; (void)num; return 0; }
int ncs_bn_recp_ctx_set_stub(void) { return 0; }
int ncs_bn_mod_mul_recp_stub(void) { return 0; }
unsigned int ncs_obj_nid2obj_stub(int nid) { (void)nid; return 0; }
int ncs_obj_obj2nid_stub(void *obj) { (void)obj; return 0; }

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
