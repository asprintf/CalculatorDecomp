/* CFLAGS: -Os */
/* Cipher, hash and RSA method tables of the NCS crypto library.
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

struct CipherMethod g_ncs_des_method = {
    { (NcsFn)ncs_des_stub0, (NcsFn)ncs_des_stub1, ncs_des_stub2,
      ncs_des_stub3, ncs_des_stub4, ncs_des_stub5 }, 128, 8
};
struct CipherMethod g_ncs_des3_method = {
    { (NcsFn)ncs_des3_stub0, (NcsFn)ncs_des3_stub1, ncs_des3_stub2,
      ncs_des3_stub3, ncs_des3_stub4, ncs_des3_stub5 }, 384, 8
};
struct CipherMethod g_ncs_blowfish_method = {
    { (NcsFn)ncs_blowfish_stub0, (NcsFn)ncs_blowfish_stub1, ncs_blowfish_stub2,
      ncs_blowfish_stub3, ncs_blowfish_stub4, ncs_blowfish_stub5 }, 4168, 8
};
struct CipherMethod g_ncs_cast_method = {
    { (NcsFn)ncs_cast_stub0, (NcsFn)ncs_cast_stub1, ncs_cast_stub2,
      ncs_cast_stub3, ncs_cast_stub4, ncs_cast_stub5 }, 132, 8
};
struct CipherMethod g_ncs_rc2_method = {
    { (NcsFn)ncs_rc2_stub0, (NcsFn)ncs_rc2_stub1, ncs_rc2_stub2,
      ncs_rc2_stub3, 0, 0 }, 256, 8
};
struct CipherMethod g_ncs_aes_method = {
    { (NcsFn)ncs_aes_stub0, (NcsFn)ncs_aes_stub1, ncs_aes_stub2,
      ncs_aes_stub3, ncs_aes_stub4, ncs_aes_stub5 }, 244, 16
};
struct StreamMethod g_ncs_rc4_method = {
    { (NcsFn)ncs_rc4_stub0, (NcsFn)ncs_rc4_stub1, ncs_rc4_stub2 }, 1032u
};
NcsFn g_ncs_unknown_method[3] = { (NcsFn)ncs_unknown_stub0, (NcsFn)ncs_unknown_stub1, (NcsFn)ncs_unknown_stub2 };

struct HashMethod g_ncs_md4_method = { (NcsFn)ncs_md4_stub_init, (NcsFn)ncs_md4_stub_update, (NcsFn)ncs_md4_stub_final, 64, 16 };
struct HashMethod g_ncs_md5_method = { (NcsFn)ncs_md5_stub_init, (NcsFn)ncs_md5_stub_update, (NcsFn)ncs_md5_stub_final, 64, 16 };
struct HashMethod g_ncs_sha1_method = { (NcsFn)SHA1_Init, (NcsFn)SHA1_Update, (NcsFn)SHA1_Final, 64, 20 };
struct HashMethod g_ncs_sha256_method = { (NcsFn)ncs_sha256_stub_init, (NcsFn)ncs_sha256_stub_update, (NcsFn)ncs_sha256_stub_final, 64, 32 };

/* Signature methods for PKCS#1 digests and for raw RSA. */
struct NcsSigMethod g_ncs_sig_methods[2] = {
    { ncs_sig_stub, (NcsSigFn)rsa_sign_digest_info, (NcsSigFn)rsa_verify_pkcs1_digest },
    { ncs_sig_stub, (NcsSigFn)rsa_priv_op_with_key, (NcsSigFn)rsa_verify_raw },
};
NcsFn g_ncs_rsa_functions[6] = {
    (NcsFn)RSA_public_encrypt,
    (NcsFn)RSA_private_encrypt,
    (NcsFn)RSA_public_decrypt,
    (NcsFn)RSA_private_decrypt,
    (NcsFn)d2i_RSAPublicKey,
    (NcsFn)d2i_RSAPrivateKey,
};

/* BIGNUM constant 1, returned by BN_value_one. */
unsigned int g_bn_one_data = 1;
struct NcsBn g_bn_one = { &g_bn_one_data, 1, 1, 0, 0 };

/* software RSA implementation (RSA_METHOD without the name field). */
const struct NcsRsaMeth g_rsa_eay_method = {
    RSA_eay_public_encrypt,
    RSA_eay_public_decrypt,
    RSA_eay_private_encrypt,
    RSA_eay_private_decrypt,
    RSA_eay_mod_exp,
    BN_mod_exp_mont,
    RSA_eay_init,
    RSA_eay_finish,
    0, { 0, 0 }
};
