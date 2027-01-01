/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Algorithms left out of this NCS build. The method tables in ncs_methods.c still point at most of them,
   so they are named by address unless the OpenSSL name is known. */

#include "nucleus.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

int ncs_stub_182d4(void) { return 0; }

int ncs_stub_182dc(void) { return 0; }

void ncs_stub_182e4(void) {}

void ncs_stub_182e8(void) {}

void ncs_stub_182ec(void) {}

void ncs_stub_182f0(void) {}

int ncs_stub_182f4(void) { return 0; }

int ncs_stub_182fc(void) { return 0; }

void ncs_stub_18304(void) {}

void ncs_stub_18308(void) {}

void ncs_stub_1830c(void) {}

void ncs_stub_18310(void) {}

int ncs_stub_18314(void) { return 0; }

int ncs_stub_1831c(void) { return 0; }

void ncs_stub_18324(void) {}

void ncs_stub_18328(void) {}

void ncs_stub_1832c(void) {}

void ncs_stub_18330(void) {}

void ncs_stub_18334(void) {}

int ncs_stub_18338(void) { return 0; }

int ncs_stub_18340(void) { return 0; }

int ncs_stub_18348(void) { return 0; }

int ncs_stub_18350(void) { return 0; }

int ncs_stub_18358(void) { return 0; }

int ncs_stub_18360(void) { return 0; }

/* unused OpenSSL/crypto stubs returning 0. */
int SHA1_Init(void *ctx) { (void)ctx; return 0; }

int SHA1_Update(void *ctx, const void *data, unsigned int len) { (void)ctx; (void)data; (void)len; return 0; }

int SHA1_Final(void *ctx, void *md) { (void)ctx; (void)md; return 0; }

int SHA1(const unsigned char *d, unsigned int n, unsigned char *md) { (void)d; (void)n; (void)md; return 0; }

int ncs_stub_18388(void) { return 0; }

int ncs_stub_18390(void) { return 0; }

int ncs_stub_18398(void) { return 0; }

int ncs_stub_183a0(void) { return 0; }

int ncs_stub_183a8(void) { return 0; }

void ncs_stub_183b0(void) {}

void ncs_stub_183b4(void) {}

void ncs_stub_183b8(void) {}

void ncs_stub_183bc(void) {}

int ncs_stub_183c0(void) { return 0; }

void X509_SIG_free(void *p) { (void)p; }

int i2d_X509_SIG(void *di, unsigned char **pp) { (void)di; (void)pp; return 0; }

void **d2i_X509_SIG(int a, unsigned char **pp, int len) { (void)a; (void)pp; (void)len; return 0; }

int RAND_bytes(unsigned char *buf, int num) { (void)buf; (void)num; return 0; }

/* Kept out of ncs_bn.c: its callers would drop calls to empty functions in the same file. */
void BN_RECP_CTX_init(void *recp) { (void)recp; }

void BN_RECP_CTX_free(void *recp) { (void)recp; }

int BN_RECP_CTX_set(void *recp, const void *m, void *ctx) { (void)recp; (void)m; (void)ctx; return 0; }

int BN_mod_mul_reciprocal(void *r, const void *a, const void *b, void *recp, void *ctx)
{
    (void)r; (void)a; (void)b; (void)recp; (void)ctx;
    return 0;
}

unsigned int OBJ_nid2obj(int nid) { (void)nid; return 0; }

int OBJ_obj2nid(void *obj) { (void)obj; return 0; }

int ncs_stub_1840c(void) { return 0; }

int ncs_stub_18414(void) { return 0; }

void ncs_stub_1841c(void) {}

void ncs_stub_18420(void) {}

int ncs_stub_18424(void) { return 0; }

int ncs_stub_1842c(void) { return 0; }

void ncs_stub_18434(void) {}

int ncs_stub_18438(void) { return 0; }

int ncs_stub_18440(void) { return 0; }

int ncs_stub_18448(void) { return 0; }

int ncs_stub_18450(void) { return 0; }

int ncs_stub_18458(void) { return 0; }

int ncs_stub_18460(void) { return 0; }

int ncs_stub_18468(void) { return 0; }

void ncs_stub_18470(void) {}

void ncs_stub_18474(void) {}

void ncs_stub_18478(void) {}

void ncs_stub_1847c(void) {}

void ncs_stub_18480(void) {}

void ncs_stub_18484(void) {}
