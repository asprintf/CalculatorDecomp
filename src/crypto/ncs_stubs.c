/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Algorithms left out of this NCS build. The method tables in ncs_methods.c still point at most of them,
   so they are named by address unless the OpenSSL name is known. */

#include "ncs.h"

int ncs_des3_stub0(void) { return 0; }

int ncs_des3_stub1(void) { return 0; }

void ncs_des3_stub2(void) {}

void ncs_des3_stub3(void) {}

void ncs_des3_stub4(void) {}

void ncs_des3_stub5(void) {}

int ncs_cast_stub0(void) { return 0; }

int ncs_cast_stub1(void) { return 0; }

void ncs_cast_stub2(void) {}

void ncs_cast_stub3(void) {}

void ncs_cast_stub4(void) {}

void ncs_cast_stub5(void) {}

int ncs_des_stub0(void) { return 0; }

int ncs_des_stub1(void) { return 0; }

void ncs_des_stub_unused(void) {}

void ncs_des_stub2(void) {}

void ncs_des_stub3(void) {}

void ncs_des_stub4(void) {}

void ncs_des_stub5(void) {}

int ncs_md4_stub_init(void) { return 0; }

int ncs_md4_stub_update(void) { return 0; }

int ncs_md4_stub_final(void) { return 0; }

int ncs_md5_stub_init(void) { return 0; }

int ncs_md5_stub_update(void) { return 0; }

int ncs_md5_stub_final(void) { return 0; }

/* unused OpenSSL/crypto stubs returning 0. */
int SHA1_Init(void *ctx) { (void)ctx; return 0; }

int SHA1_Update(void *ctx, const void *data, unsigned int len) { (void)ctx; (void)data; (void)len; return 0; }

int SHA1_Final(void *ctx, void *md) { (void)ctx; (void)md; return 0; }

int SHA1(const unsigned char *d, unsigned int n, unsigned char *md) { (void)d; (void)n; (void)md; return 0; }

int ncs_sha256_stub_init(void) { return 0; }

int ncs_sha256_stub_update(void) { return 0; }

int ncs_sha256_stub_final(void) { return 0; }

int ncs_blowfish_stub0(void) { return 0; }

int ncs_blowfish_stub1(void) { return 0; }

void ncs_blowfish_stub2(void) {}

void ncs_blowfish_stub3(void) {}

void ncs_blowfish_stub4(void) {}

void ncs_blowfish_stub5(void) {}

int ncs_sig_stub(void) { return 0; }

void X509_SIG_free(struct NcsX509Sig *p) { (void)p; }

int i2d_X509_SIG(const struct NcsX509Sig *di, unsigned char **pp) { (void)di; (void)pp; return 0; }

struct NcsX509Sig *d2i_X509_SIG(struct NcsX509Sig **a, unsigned char **pp, int len) { (void)a; (void)pp; (void)len; return 0; }

int RAND_bytes(unsigned char *buf, int num) { (void)buf; (void)num; return 0; }

/* Kept out of ncs_bn.c: its callers would drop calls to empty functions in the same file. */
void BN_RECP_CTX_init(struct NcsRecp *recp) { (void)recp; }

void BN_RECP_CTX_free(struct NcsRecp *recp) { (void)recp; }

int BN_RECP_CTX_set(struct NcsRecp *recp, const struct NcsBn *m, struct NcsBnCtx *ctx) { (void)recp; (void)m; (void)ctx; return 0; }

int BN_mod_mul_reciprocal(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b, struct NcsRecp *recp, struct NcsBnCtx *ctx)
{
    (void)r; (void)a; (void)b; (void)recp; (void)ctx;
    return 0;
}

struct Asn1Object *OBJ_nid2obj(int nid) { (void)nid; return 0; }

int OBJ_obj2nid(const struct Asn1Object *obj) { (void)obj; return 0; }

int ncs_rc2_stub0(void) { return 0; }

int ncs_rc2_stub1(void) { return 0; }

void ncs_rc2_stub2(void) {}

void ncs_rc2_stub3(void) {}

int ncs_rc4_stub0(void) { return 0; }

int ncs_rc4_stub1(void) { return 0; }

void ncs_rc4_stub2(void) {}

int ncs_unknown_stub0(void) { return 0; }

int ncs_unknown_stub1(void) { return 0; }

int ncs_unknown_stub2(void) { return 0; }

int ncs_aes_stub0(void) { return 0; }

int ncs_aes_stub1(void) { return 0; }

int ncs_aes_stub_unused0(void) { return 0; }

int ncs_aes_stub_unused1(void) { return 0; }

void ncs_aes_stub_unused2(void) {}

void ncs_aes_stub_unused3(void) {}

void ncs_aes_stub2(void) {}

void ncs_aes_stub3(void) {}

void ncs_aes_stub4(void) {}

void ncs_aes_stub5(void) {}
