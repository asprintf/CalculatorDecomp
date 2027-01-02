/* CFLAGS: -Os -fstack-protector */
/* mf-data driver (23): manufacturing data, boot image headers and signed block checks. */

#include "mf_data.h"
#include "crypt_sha.h"
#include "drv.h"
#include "libc.h"
#include "nand_client.h"
#include "nand_parts.h"
#include "nucleus/nucleus.h"
#include "sys_stubs.h"
#include "tlv.h"

#define BSWAP32(v) (((v) >> 24) | (((v) & 0x00FF0000u) >> 8) | (((v) & 0x0000FF00u) << 8) | ((v) << 24))

/* Copy a big-endian value of at most sizeof(dst) bytes and swap it in place. */
#define READ_BE16_TRUNC(dst, src, len)                           do {                                                             memcpy(&(dst), (src), (len) >= 2u ? 2u : (len));             (dst) = ((dst) >> 8) | ((dst) << 8);                     } while (0)
#define READ_BE32_TRUNC(dst, src, len)                           do {                                                             memcpy(&(dst), (src), (len) >= 4u ? 4u : (len));             (dst) = BSWAP32(dst);                                    } while (0)

/* Fields parsed from the "mf-data" TLV block. */
struct MfInfo {
    unsigned short model_id;    /* +0x00 */
    unsigned short val_5200;    /* +0x02 */
    unsigned char str_5300[8];  /* +0x04, NUL-terminated */
    unsigned int val_5400;      /* +0x0C */
    unsigned int nand_quad;      /* +0x10 */
    unsigned int code_len;      /* +0x14 */
    unsigned int code_off;      /* +0x18, relative to the start of the block */
    unsigned int dram_table_len;     /* +0x1C, tag 0x5500 */
    unsigned int dram_table_off;     /* +0x20, tag 0x5500 */
    unsigned int val_5710;      /* +0x24 */
    unsigned int val_5720;      /* +0x28 */
    unsigned int val_5700;      /* +0x2C */
    unsigned int val_5730;      /* +0x30 */
};

struct MfDesc {
    struct MfInfo *info;
    const struct MfInfo *defaults;
    unsigned char state;        /* 2 = defaults copied, 3 = parsed from flash */
};

typedef unsigned char *(*TlvFindFn)(const unsigned char *data, unsigned int len);

/* How to find the signature and the certificate in the manufacturing data. */
struct TlvFinders {
    TlvFindFn find_sig;
    TlvFindFn find_cert;
};

struct TlvCallbacks {
    struct TlvFinders boot_rom;     /* for boot stage 0 */
    struct TlvFinders later_stage;
    struct TlvFinders active;
};

extern struct TlvCallbacks g_tlv_cbs;

struct Driver *mf_get_handle(void)
{
    if (!g_mf_handle)
        g_mf_handle = drv_open(23, -1);
    return g_mf_handle;
}

int mf_ioctl(struct DrvReq *req)
{
    void *h = mf_get_handle();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

int mf_cmd_read_code(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3FEu;
    req.timeout = 0;
    req.arg1 = (unsigned int)ptr;
    return mf_ioctl(&req);
}

unsigned int mf_cmd_get_code_size(void)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    req.timeout = 0;
    return mf_ioctl(&req) == 0 ? req.arg0 : 0u;
}

unsigned int mf_cmd_get_nand_quad(void)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    req.timeout = 0;
    return mf_ioctl(&req) == 0 ? req.arg0 : 0u;
}

int mf_cmd_1019(void)
{
    struct DrvReq req;
    req.cmd = 0x3FBu;
    req.timeout = 0;
    return mf_ioctl(&req);
}

unsigned char mf_cmd_get_state(void)
{
    struct DrvReq req;
    req.cmd = 0x3FAu;
    req.timeout = 0;
    return mf_ioctl(&req) == 0 ? (unsigned char)req.arg0 : 0u;
}

unsigned short mf_cmd_1012(void)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    req.timeout = 0;
    return mf_ioctl(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

int mf_cmd_get_tags_57xx(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3F9u;
    req.timeout = 0;
    req.arg1 = (unsigned int)ptr;
    return mf_ioctl(&req);
}

int mf_cmd_get_str_5300(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3EEu;
    req.timeout = 0;
    req.arg1 = (unsigned int)ptr;
    return mf_ioctl(&req);
}

int mf_cmd_read_dram_table(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3EDu;
    req.timeout = 0;
    req.arg1 = (unsigned int)ptr;
    return mf_ioctl(&req);
}

unsigned int mf_cmd_get_dram_table_count(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.timeout = 0;
    return mf_ioctl(&req) == 0 ? req.arg0 : 0u;
}

unsigned short mf_cmd_get_tag_5200(void)
{
    struct DrvReq req;
    req.cmd = MF_CMD_GET_TAG_5200;
    req.timeout = 0;
    return mf_ioctl(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

unsigned short mf_cmd_get_model_id(void)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    req.timeout = 0;
    return mf_ioctl(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

/* register TLV lookup callbacks (sel 0: for the boot ROM itself, else for the later stages). */
void boot_set_tlv_cbs(int sel, void *cb1, void *cb2)
{
    if (sel == 0) {
        g_tlv_cbs.boot_rom.find_sig = cb1;
        g_tlv_cbs.boot_rom.find_cert = cb2;
    } else {
        g_tlv_cbs.later_stage.find_sig = cb1;
        g_tlv_cbs.later_stage.find_cert = cb2;
    }
}

/* use the built-in default values. */
void mf_set_defaults(struct MfDesc *desc)
{
    memcpy(desc->info, desc->defaults, sizeof(struct MfInfo));
    desc->state = 2u;
}

/* read the SDRAM init table from flash (big-endian words), or copy the built-in one. */
int mf_read_dram_table(const struct MfDesc *desc, unsigned char *dst)
{
    const struct MfInfo *def = desc->defaults;
    const struct MfInfo *info = desc->info;

    if (info->dram_table_off != def->dram_table_off && desc->state == 3u) {
        unsigned int len = info->dram_table_len;
        unsigned int base = nand_part_cmd_get_start(0u);
        if ((unsigned char)nand_read_skip_bad(dst, len, base + info->dram_table_off, 0u, 0u, 0) != 0u) {
            unsigned int aligned = len & 0x3FFFCu;
            unsigned int i;
            for (i = 0u; i != aligned; i += 4u) {
                unsigned int v = *(unsigned int *)(dst + i);
                *(unsigned int *)(dst + i) = BSWAP32(v);
            }
        } else {
            memcpy(dst, (const void *)def->dram_table_off, def->dram_table_len);
            return -104;
        }
    } else {
        memcpy(dst, (const void *)def->dram_table_off, def->dram_table_len);
    }
    return 0;
}

/* read the code block that boot_run_mf_code runs. */
int mf_read_code(struct MfDesc *desc, void *dst)
{
    struct MfInfo *info = desc->info;
    unsigned int len = info->code_len;
    unsigned int off = nand_part_cmd_get_start(0u) + info->code_off;
    int ok = nand_read_skip_bad((unsigned char *)dst, (int)len, off, 0u, 0u, 0);

    return (ok & 0xFF) ? 0 : -104;
}

/* simple one-shot SHA-256 hash with canary check. */
void sha256_hash(const unsigned char *data, unsigned int len, void *out, unsigned int *out_len)
{
    struct Sha256Ctx ctx;

    sha256_reset(&ctx);
    sha256_update(&ctx, data, len);
    sha256_final(&ctx, out, out_len);
}

/* verify SHA-256 + RSA signature of a 0x5000-tagged block and wipe tail. */
int mf_verify_signed_block(unsigned char *buf, unsigned int *len_io)
{
    unsigned int hash_len = 32u;
    unsigned char hash[32];
    int ok = 0;

    if (read_be16_mask(buf) == 0x5000u && buf != 0) {
        unsigned int total = asn1_hdr_len(buf) + tlv_read_len(buf) + 2u;
        if (total <= *len_io) {
            sha256_hash(buf, total, hash, &hash_len);
            {
                unsigned char *sig_tlv = g_tlv_cbs.active.find_sig(buf, *len_io);
                if (sig_tlv) {
                    unsigned char *cert = g_tlv_cbs.active.find_cert(buf, *len_io);
                    if (cert) {
                        unsigned int cert_rem = *len_io + (unsigned int)(buf - cert);
                        if (tlv_verify_cert_header(832, cert, cert_rem) != 0) {
                            unsigned char *sig = asn1_skip_hdr(sig_tlv);
                            if (sig && tlv_read_len(sig_tlv) == 256u) {
                                unsigned short key_len;
                                const unsigned char *key = tlv_find_subtag_2a0(cert, cert_rem, &key_len);
                                if (key && (unsigned char)crypto_verify_sig_sizes(hash, (unsigned short)hash_len,
                                                                       sig, 256u, key, key_len) == 0u) {
                                    memset(buf + total, 0xFF, *len_io - total);
                                    *len_io = total;
                                    ok = 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return ok;
}

/* fill desc->info from the TLV entries nested in an mf-data block. */
void mf_parse_block(const unsigned char *buf, unsigned int len, struct MfDesc *desc)
{
    struct MfInfo *info = desc->info;
    const unsigned char *p = tlv_next_entry(buf, len);

    while (p != 0) {
        unsigned int tag = read_be16_mask(p);
        unsigned int vlen = tlv_read_len(p);
        const unsigned char *val = asn1_skip_hdr((unsigned char *)p);

        switch (tag) {
        case 0x5100u:
            READ_BE16_TRUNC(info->model_id, val, vlen);
            break;
        case 0x5200u:
            READ_BE16_TRUNC(info->val_5200, val, vlen);
            break;
        case 0x5300u:
            memset(info->str_5300, 0, 8u);
            memcpy(info->str_5300, val, vlen >= 7u ? 7u : vlen);
            break;
        case 0x5400u:
            READ_BE32_TRUNC(info->val_5400, val, vlen);
            break;
        case 0x5500u:
            info->dram_table_len = vlen;
            info->dram_table_off = val - buf;
            break;
        case 0x5600u: {
            unsigned int v;

            memcpy(&v, val, 4u);
            info->nand_quad = BSWAP32(v);
            break;
        }
        case 0x5900u:
            info->code_len = vlen;
            info->code_off = val - buf;
            break;
        case 0x5700u:
            READ_BE32_TRUNC(info->val_5700, val, vlen);
            break;
        case 0x5710u:
            READ_BE32_TRUNC(info->val_5710, val, vlen);
            break;
        case 0x5720u:
            READ_BE32_TRUNC(info->val_5720, val, vlen);
            break;
        case 0x5730u:
            READ_BE32_TRUNC(info->val_5730, val, vlen);
            break;
        default:
            break;
        }
        p = tlv_next_entry(p, (unsigned int)(buf - p) + len);
    }
    desc->state = 3u;
}

/* load, validate, and process mf-data partition. */
void mf_load(struct Driver *drv, struct MfDesc *desc)
{
    void *buf = 0;
    unsigned int len = nand_part_cmd_get_size(0u);
    int st;

    st = DMC_Allocate_Memory(drv->pools[0], &buf, len, 0u);
    if (st == 0) {
        st = (unsigned char)nand_read_skip_bad(buf, len, nand_part_cmd_get_start(0u), 0u, 0u, 0);
        if (st != 0) {
            st = mf_verify_signed_block(buf, &len);
            if (st != 0) {
                drv->name = "mf-data{validated}";
                mf_parse_block(buf, len, desc);
            } else {
                memset(buf, st, len);
            }
        } else {
            memset(buf, st, len);
        }
    }
    if (buf)
        DMC_Deallocate_Memory(buf);
}

void mf_data_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    struct MfDesc *desc;
    int cmd;
    struct MfInfo *info;

    req->status = -15;
    drv = (struct Driver *)nu->info;
    desc = (struct MfDesc *)drv->priv;
    if (!desc)
        return;
    cmd = (int)req->cmd;
    req->status = 0;
    info = desc->info;
    switch (cmd) {
    case 1: {
        drv->name = "mf-data{default}";
        if (boot_get_stage() == 0) {
            g_tlv_cbs.active.find_sig = g_tlv_cbs.boot_rom.find_sig;
            g_tlv_cbs.active.find_cert = g_tlv_cbs.boot_rom.find_cert;
        } else {
            g_tlv_cbs.active.find_sig = g_tlv_cbs.later_stage.find_sig;
            g_tlv_cbs.active.find_cert = g_tlv_cbs.later_stage.find_cert;
        }
        mf_set_defaults(desc);
        mf_load(drv, desc);
        return;
    }
    case 7: {
        g_tlv_cbs.active.find_sig = 0;
        g_tlv_cbs.active.find_cert = 0;
        desc->state = 0u;
        return;
    }
    case 100:
    case 101:
        return;
    case 1001:
        mf_set_defaults(desc);
        return;
    case 1002:
        req->arg0 = info->model_id;
        return;
    case 1003:
        req->arg0 = info->val_5200;
        return;
    case 1004:
        req->arg0 = info->dram_table_len >> 3;
        return;
    case 1005:
        req->status = mf_read_dram_table(desc, (void *)req->arg1);
        return;
    case 1006:
        memcpy((void *)req->arg1, info->str_5300, 8u);
        return;
    case 1018:
        req->arg0 = desc->state;
        return;
    case 1019:
        return;
    case 1020:
        req->arg0 = info->nand_quad;
        return;
    case 1021:
        req->arg0 = info->code_len;
        return;
    case 1022:
        req->status = -106;
        if (info->code_len != 0u)
            req->status = mf_read_code(desc, (void *)req->arg1);
        return;
    case 1017:
        memcpy((void *)req->arg1, &info->val_5710, 16u);
        return;
    default:
        req->status = -6;
        return;
    }
}

void init_tlv_cbs(void)
{
    boot_set_tlv_cbs(0, (void *)tlv_find_290, (void *)tlv_find_340);
}

/* find TLV tag 0x340 in buffer. */
const unsigned char *tlv_find_340(const unsigned char *buf, unsigned int bound)
{
    return tlv_find_tag(buf, bound, 0x340u);
}

const unsigned char *tlv_find_290(const unsigned char *buf, unsigned int bound)
{
    return tlv_find_tag(buf, bound, 0x290u);
}
