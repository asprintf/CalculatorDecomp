/* CFLAGS: -Os */
/* Cipher, hash and RSA method tables of the NCS crypto library (0xA40288C0..0xA40289F3, 0x00022310).
   Only SHA-1 and RSA are present in this build; the other entries are empty stubs. The algorithm
   names come from the context sizes, which equal the OpenSSL key structures on a 32-bit CPU. */

#include "ncs.h"
#include "ncs_bn.h"
#include "nucleus/nucleus.h"

typedef void (*NcsFn)();

struct CipherMethod {
    NcsFn fn[6];
    unsigned short ctx_size;
    unsigned short block_size;
};

struct StreamMethod {
    NcsFn fn[3];
    unsigned int ctx_size;
};

struct HashMethod {
    NcsFn init;
    NcsFn update;
    NcsFn final;
    unsigned short block_size;
    unsigned short digest_size;
};

void ncs_stub_18314();
void ncs_stub_1831c();
void ncs_stub_18328();
void ncs_stub_1832c();
void ncs_stub_18330();
void ncs_stub_18334();
void ncs_stub_182d4();
void ncs_stub_182dc();
void ncs_stub_182e4();
void ncs_stub_182e8();
void ncs_stub_182ec();
void ncs_stub_182f0();
void ncs_stub_183a0();
void ncs_stub_183a8();
void ncs_stub_183b0();
void ncs_stub_183b4();
void ncs_stub_183b8();
void ncs_stub_183bc();
void ncs_stub_182f4();
void ncs_stub_182fc();
void ncs_stub_18304();
void ncs_stub_18308();
void ncs_stub_1830c();
void ncs_stub_18310();
void ncs_stub_1840c();
void ncs_stub_18414();
void ncs_stub_1841c();
void ncs_stub_18420();
void ncs_stub_18450();
void ncs_stub_18458();
void ncs_stub_18478();
void ncs_stub_1847c();
void ncs_stub_18480();
void ncs_stub_18484();
void ncs_stub_18424();
void ncs_stub_1842c();
void ncs_stub_18434();
void ncs_stub_18438();
void ncs_stub_18440();
void ncs_stub_18448();
void ncs_stub_18338();
void ncs_stub_18340();
void ncs_stub_18348();
void ncs_stub_18350();
void ncs_stub_18358();
void ncs_stub_18360();
void ncs_stub_18388();
void ncs_stub_18390();
void ncs_stub_18398();
void ncs_stub_183c0();
int rsa_verify_raw();
int RSA_eay_init();
int RSA_eay_finish();

struct CipherMethod g_ncs_des_method = {
    { ncs_stub_18314, ncs_stub_1831c, ncs_stub_18328,
      ncs_stub_1832c, ncs_stub_18330, ncs_stub_18334 }, 128, 8
};
struct CipherMethod g_ncs_des3_method = {
    { ncs_stub_182d4, ncs_stub_182dc, ncs_stub_182e4,
      ncs_stub_182e8, ncs_stub_182ec, ncs_stub_182f0 }, 384, 8
};
struct CipherMethod g_ncs_blowfish_method = {
    { ncs_stub_183a0, ncs_stub_183a8, ncs_stub_183b0,
      ncs_stub_183b4, ncs_stub_183b8, ncs_stub_183bc }, 4168, 8
};
struct CipherMethod g_ncs_cast_method = {
    { ncs_stub_182f4, ncs_stub_182fc, ncs_stub_18304,
      ncs_stub_18308, ncs_stub_1830c, ncs_stub_18310 }, 132, 8
};
struct CipherMethod g_ncs_rc2_method = {
    { ncs_stub_1840c, ncs_stub_18414, ncs_stub_1841c,
      ncs_stub_18420, 0, 0 }, 256, 8
};
struct CipherMethod g_ncs_aes_method = {
    { ncs_stub_18450, ncs_stub_18458, ncs_stub_18478,
      ncs_stub_1847c, ncs_stub_18480, ncs_stub_18484 }, 244, 16
};
struct StreamMethod g_ncs_rc4_method = {
    { ncs_stub_18424, ncs_stub_1842c, ncs_stub_18434 }, 1032u
};
NcsFn g_ncs_unknown_8978[3] = { ncs_stub_18438, ncs_stub_18440, ncs_stub_18448 };

struct HashMethod g_ncs_md4_method = { ncs_stub_18338, ncs_stub_18340, ncs_stub_18348, 64, 16 };
struct HashMethod g_ncs_md5_method = { ncs_stub_18350, ncs_stub_18358, ncs_stub_18360, 64, 16 };
struct HashMethod g_ncs_sha1_method = { (NcsFn)SHA1_Init, (NcsFn)SHA1_Update, (NcsFn)SHA1_Final, 64, 20 };
struct HashMethod g_ncs_sha256_method = { ncs_stub_18388, ncs_stub_18390, ncs_stub_18398, 64, 32 };

/* Signature methods: {unused, sign, verify} for PKCS#1 digests and for raw RSA. */
NcsFn g_vtable_89c4[6] = {
    ncs_stub_183c0, (NcsFn)rsa_sign_digest_info, (NcsFn)rsa_verify_pkcs1_digest,
    ncs_stub_183c0, (NcsFn)rsa_priv_op_with_key, (NcsFn)rsa_verify_raw,
};
NcsFn g_ncs_rsa_functions[6] = {
    (NcsFn)RSA_public_encrypt,
    (NcsFn)RSA_private_encrypt,
    (NcsFn)RSA_public_decrypt,
    (NcsFn)RSA_private_decrypt,
    (NcsFn)d2i_RSAPublicKey,
    (NcsFn)d2i_RSAPrivateKey,
};

/* BIGNUM constant 1, returned by 0x00019EB4 (BN_value_one). */
struct NcsBnConst {
    unsigned int *d;
    int top, dmax, neg, flags;
};
unsigned int g_bn_one_data = 1;
struct NcsBnConst g_var_89f4 = { &g_bn_one_data, 1, 1, 0, 0 };

/* 0x00022310: software RSA implementation (RSA_METHOD without the name field). */
const NcsFn g_rsa_eay_method[11] = {
    (NcsFn)RSA_eay_public_encrypt,
    (NcsFn)RSA_eay_public_decrypt,
    (NcsFn)RSA_eay_private_encrypt,
    (NcsFn)RSA_eay_private_decrypt,
    (NcsFn)RSA_eay_mod_exp,
    (NcsFn)BN_mod_exp_mont,
    (NcsFn)RSA_eay_init,
    (NcsFn)RSA_eay_finish,
    0, 0, 0
};
