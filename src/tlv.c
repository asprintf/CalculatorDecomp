/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Boot version strings and TLV certificate/image verification (0x0000FC30..0x00010D74). */

#include "libc.h"

extern char g_ver_buf_8320[];
extern const char g_boot_100_msg[];
extern volatile unsigned int g_var_ec00;
extern const char g_build_date_str[];
extern void panic_code_16(void) __attribute__((noreturn));
extern void console_printf(const char *fmt, ...);
extern unsigned int pmu_get_clock_freq(unsigned int id);
extern unsigned int model_init_3e34(void);
extern unsigned short thunk_30ac(void);
extern unsigned short thunk_3078(void);
extern unsigned char call_8184_u8(void);
extern unsigned char call_81e0_u8(void);
extern int vtable89c4_call_fn2(unsigned int desc);
extern int vtable89c4_call_fn1(unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e, unsigned int f);
extern int auth_is_dev_mode(void);
extern void *auth_get_root_table(void);
extern void *auth_get_entry(unsigned int idx);
extern unsigned short auth_entry_size(void);
extern int sha256_hash_chunked(const unsigned char *data, unsigned int len, void *out, unsigned int out_len);
extern unsigned int asn1_hdr_len_1007c(const unsigned char *p);
extern unsigned int drv_get_u8_13(void);
extern void *drv23_get_u32_3ec(unsigned int idx);
extern unsigned short drv23_get_u16_3eb(unsigned int idx);
extern int drv23_cmd_3fe(unsigned int a);
extern void *drv_get_handle_23(void);
extern int is_model_101(void);

struct ImgVerifyCtx {
    unsigned int w[32];
};

unsigned char *asn1_skip_hdr_100c0(unsigned char *p);
unsigned int read_be16_mask_100d8(const void *p);
int tlv_match_model_id(const unsigned char *ctx);
char *boot_get_version_str(void);
unsigned int tlv_read_len(const unsigned char *p);
unsigned int boot_get_version_u32(void);
int crypto_dispatch_desc21(unsigned int a0, unsigned short a1, unsigned int a2, unsigned short a3, unsigned int a4, unsigned short a5);
const unsigned char *tlv_next_entry(const unsigned char *p, unsigned int bound);
int tlv_read_uint(const unsigned char *p, unsigned int *out);
int ascii_parse_uint_bounded(const char *s, unsigned int len);
void boot_print_clocks(void);
int crypto_verify_sig_sizes(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned short a5);
const unsigned char *tlv_find_tag(const unsigned char *buf, unsigned int bound, unsigned int target);
const unsigned char *tlv_find_subtag_2a0(const unsigned char *buf, unsigned short bound, unsigned short *out_len);
int tlv_read_tag_80e0(const unsigned char *buf, unsigned int bound, unsigned char *out);
unsigned int version_parse_dotted(const char *s, unsigned int len);
int tlv_collect_tags_8010(const unsigned char *buf, unsigned int bound, unsigned char *out);
int tlv_parse_u32_pair_8080(unsigned int data, unsigned int len, unsigned int *out);
int tlv_parse_version_flags(const unsigned char *data, unsigned int len, unsigned int *out);
int tlv_init_header_desc(unsigned int data, unsigned int len, unsigned int *out);
void tlv_read_str_8040(unsigned int data, unsigned int len, unsigned char *out);
int tlv_parse_header_desc(unsigned int data, unsigned int len, unsigned int *out);
int tlv_verify_cert_header(int expected_tag, unsigned int data, unsigned int len);
int tlv_verify_signed_image(unsigned int a0, unsigned int a1, unsigned int data, unsigned int data_len, struct ImgVerifyCtx ctx);
int asn1_decode_80a0(const void *a, const void *b, unsigned char *obj);
void boot_print_banner_info(void);

/* 0x000100C0: skip ASN.1 tag/length header. */
unsigned char *asn1_skip_hdr_100c0(unsigned char *p)
{
    return p + asn1_hdr_len_1007c(p) + 2;
}

/* 0x000100D8: read big-endian u16 masked with 0xFFF0. */
unsigned int read_be16_mask_100d8(const void *p)
{
    unsigned short v;
    memcpy_thunk(&v, p, 2u);
    return (unsigned int)(((v >> 8) | (v << 8)) & 0xFFF0u);
}

/* 0x00010450: check whether thunk_30ac() matches any entry at ctx[104 + 2*i]. */
int tlv_match_model_id(const unsigned char *ctx)
{
    unsigned int v = thunk_30ac();
    unsigned int count = *(const unsigned int *)(ctx + 100);
    unsigned int i;

    for (i = 0; i < count; i++) {
        if (v == ctx[104 + 2 * i])
            return 1;
    }
    return 0;
}

/* 0x0000FC30: lazily format boot version string "5.0.0.42" into g_ver_buf_8320. */
char *boot_get_version_str(void)
{
    static const char major[] = "5";
    static const char minor[] = "00";
    static const char build[] = "42";
    char *dst = g_ver_buf_8320;
    unsigned int pos = 0;
    unsigned int i, mlen;

    if (dst[0] != '\0')
        return dst;
    for (i = 0; i < strlen(major); i++)
        dst[pos++] = major[i];
    dst[pos++] = '.';
    mlen = strlen(minor);
    if (mlen <= 1u) {
        dst[pos++] = '0';
        i = 0;
    } else {
        for (i = 0; i < mlen - 1u; i++)
            dst[pos++] = minor[i];
    }
    dst[pos++] = '.';
    dst[pos++] = minor[i];
    dst[pos++] = '.';
    for (i = 0; i < strlen(build); i++)
        dst[pos++] = build[i];
    dst[pos] = '\0';
    return dst;
}

/* 0x0000FFD4: decode big-endian tag/length integer (13=u8, 14=u16, 15=u32). */
unsigned int tlv_read_len(const unsigned char *p)
{
    unsigned short hdr;
    unsigned int kind;
    unsigned short h;
    unsigned int w;

    memcpy_thunk(&hdr, p, 2u);
    hdr = (unsigned short)((hdr >> 8) | (hdr << 8));
    kind = hdr & 0xFu;
    switch (kind) {
    case 13u:
        return p[2];
    case 14u:
        memcpy_thunk(&h, p + 2, 2u);
        return (((unsigned int)h << 8) & 0xFFFFu) | ((unsigned int)h >> 8);
    case 15u:
        memcpy_thunk(&w, p + 2, 4u);
        return (w >> 24) | ((w & 0x00FF0000u) >> 8) | ((w & 0x0000FF00u) << 8) | (w << 24);
    default:
        return kind;
    }
}

/* 0x0000FD64: parse ROM build number string ("42" at 0x000217CA) into (5 << 24) | num. */
unsigned int boot_get_version_u32(void)
{
    char *s = (char *)"42";
    unsigned int i = 0u;
    unsigned int val = 0u;

    while (i < strlen(s)) {
        if (!isdigit((unsigned char)s[i])) {
            s[i] = '\0';
            break;
        }
        i++;
    }
    if (strlen(s) != 0u)
        val = (unsigned int)atoi_simple(s);
    return (val & 0xFFFFu) | 0x05000000u;
}

/* 0x0000FF44: build 21-byte descriptor on stack and dispatch vtable89c4_call_fn2. */
int crypto_dispatch_desc21(unsigned int a0, unsigned short a1, unsigned int a2, unsigned short a3,
                 unsigned int a4, unsigned short a5)
{
    unsigned char desc[24];
    int r;

    *(unsigned short *)(desc + 16) = a1;
    *(unsigned int *)(desc + 4) = a4;
    *(unsigned int *)(desc + 8) = a0;
    *(unsigned short *)(desc + 12) = a3;
    *(unsigned short *)(desc + 14) = a5;
    *(unsigned int *)(desc + 0) = a2;
    *(unsigned short *)(desc + 18) = 10u;
    desc[20] = 1u;
    return -(vtable89c4_call_fn2(desc) != 0);
}

/* 0x00010108: advance past current TLV entry if it stays within bound len. */
const unsigned char *tlv_next_entry(const unsigned char *p, unsigned int bound)
{
    unsigned int tag = read_be16_mask_100d8(p);
    unsigned int off;

    if (tag == 0xFFF0u)
        return 0;
    if (tag == 0x8000u || tag == 0x5000u || tag == 0x6000u)
        off = asn1_hdr_len_1007c(p) + 2u;
    else
        off = asn1_hdr_len_1007c(p) + tlv_read_len(p) + 2u;
    if (off >= bound)
        return 0;
    return p + off;
}

/* 0x00010250: decode 1/2/4-byte integer field from TLV entry into *out. */
int tlv_read_uint(const unsigned char *p, unsigned int *out)
{
    unsigned int len;
    unsigned char b;
    unsigned short h;
    unsigned int w;

    if (!p || !out)
        return 0;
    len = tlv_read_len(p) & 0xFFu;
    switch (len) {
    case 1u:
        memcpy_thunk(&b, asn1_skip_hdr_100c0((unsigned char *)p), 1u);
        *out = b;
        break;
    case 2u:
        memcpy_thunk(&h, asn1_skip_hdr_100c0((unsigned char *)p), 2u);
        *out = h;
        break;
    case 4u:
        memcpy_thunk(&w, asn1_skip_hdr_100c0((unsigned char *)p), 4u);
        *out = w;
        break;
    default:
        return 0;
    }
    return 1;
}

/* 0x0001072C: parse bounded ASCII decimal integer (len <= 99) with canary check. */
int ascii_parse_uint_bounded(const char *s, unsigned int len)
{
    volatile unsigned int canary = g_var_ec00;
    char buf[100];
    int val;

    if (len > 99u) {
        val = 0;
    } else {
        memset(buf, 0, 100u);
        memcpy_thunk(buf, s, len);
        val = atoi_simple(buf);
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return val;
}

/* 0x0000FDF0: print CPU/AHB/APB clock frequencies in MHz. */
void boot_print_clocks(void)
{
    unsigned int cpu = drv15_get_3fa_dispatch() / 1000000u;
    unsigned int ahb = drv15_get_3fb_dispatch() / 1000000u;
    unsigned int apb = drv15_get_3fc_dispatch() / 1000000u;

    console_printf("Clocks:  CPU = %d MHz AHB = %d MHz APB = %d MHz\r\n\r\n", cpu, ahb, apb);
}

/* 0x0000FF90: validate expected buffer sizes (32, 256, 270) and dispatch crypto_dispatch_desc21. */
int crypto_verify_sig_sizes(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3,
                 unsigned int a4, unsigned short a5)
{
    if (a3 == 256u && a5 == 0x10Eu && a1 == 32u)
        return crypto_dispatch_desc21(a0, 32u, a2, 256u, a4, 0x10Eu);
    return -1;
}

/* 0x00010178: scan TLV stream for target tag within bound length. */
const unsigned char *tlv_find_tag(const unsigned char *buf, unsigned int bound, unsigned int target)
{
    const unsigned char *p = buf;

    while (read_be16_mask_100d8(p) != target) {
        if (read_be16_mask_100d8(p) == 0xFFF0u)
            return 0;
        p = tlv_next_entry(p, bound - (unsigned int)(p - buf));
        if (!p)
            return 0;
    }
    return p;
}

/* 0x000101DC: locate sub-TLV tag 0x2A0 inside bounded container and return payload pointer. */
const unsigned char *tlv_find_subtag_2a0(const unsigned char *buf, unsigned short bound, unsigned short *out_len)
{
    const unsigned char *payload = asn1_skip_hdr_100c0((unsigned char *)buf);
    unsigned int hlen = asn1_hdr_len_1007c(buf);
    unsigned short vlen = (unsigned short)tlv_read_len(buf);
    const unsigned char *found;

    if (vlen > (unsigned short)(bound - hlen))
        return 0;
    found = tlv_find_tag(payload, vlen, 0x2A0u);
    if (!found)
        return 0;
    *out_len = (unsigned short)tlv_read_len(found);
    return asn1_skip_hdr_100c0((unsigned char *)found);
}

/* 0x000103F0: find TLV tag 0x80E0 and copy up to 4 bytes into out+96 (len at out+92). */
int tlv_read_tag_80e0(const unsigned char *buf, unsigned int bound, unsigned char *out)
{
    const unsigned char *found = tlv_find_tag(buf, bound, 0x80E0u);

    if (found) {
        const unsigned char *payload = asn1_skip_hdr_100c0((unsigned char *)found);
        unsigned int n = tlv_read_len(found);
        if (n >= 4u)
            n = 4u;
        memcpy_thunk(out + 96, payload, n);
        *(unsigned int *)(out + 92) = n;
        return 1;
    } else {
        *(unsigned int *)(out + 92) = 0u;
        return 0;
    }
}

/* 0x00010538: parse dotted version string "a.b.c" into (a<<24)|(b<<16)|c. */
unsigned int version_parse_dotted(const char *s, unsigned int len)
{
    volatile unsigned int canary = g_var_ec00;
    char buf[100];
    char *dot1, *dot2;
    unsigned int v = 0u;

    if (len <= 99u) {
        memset(buf, 0, 100u);
        memcpy_thunk(buf, s, len);
        dot1 = (char *)memchr_nz((const unsigned char *)buf, 100u, '.');
        if (dot1) {
            unsigned int a, b, c;
            *dot1++ = '\0';
            a = (unsigned int)atoi_simple(buf);
            dot2 = (char *)memchr_nz((const unsigned char *)dot1, 100u - (unsigned int)(dot1 - buf), '.');
            if (dot2) {
                unsigned char b8;
                unsigned short c16;
                *dot2++ = '\0';
                v = a << 24;
                b8 = (unsigned char)atoi_simple(dot1);
                c16 = (unsigned short)atoi_simple(dot2);
                v = (v + c16) + ((unsigned int)b8 << 16);
            }
        }
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return v;
}

/* 0x00010C30: collect hex u16 entries for all TLV tags 0x8010 into out[104..]. */
struct Tlv8010 {
    unsigned char pad[100];
    unsigned int count;
    unsigned short tags[1];
};

int tlv_collect_tags_8010(const unsigned char *buf, unsigned int bound, unsigned char *out_p)
{
    struct Tlv8010 *out = (struct Tlv8010 *)out_p;
    const unsigned char *p = buf;
    unsigned int rem = bound;
    const unsigned char *found;

    out->count = 0u;
    while ((found = tlv_find_tag(p, rem, 0x8010u)) != 0) {
        unsigned char *val;
        unsigned int len;
        rem = (unsigned int)((buf - found) + bound);
        val = asn1_skip_hdr_100c0((unsigned char *)found);
        len = tlv_read_len(found);
        out->tags[out->count++] = hex_str_to_u16(val, len);
        p = tlv_next_entry(found, rem);
        if (!p)
            break;
    }
    return 1;
}

/* 0x0001033C: parse big-endian u32 pair from TLV tag 0x8080. */
int tlv_parse_u32_pair_8080(unsigned int data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag = tlv_find_tag((const unsigned char *)data, len, 0x8080u);
    const unsigned char *p;
    unsigned int v;

    if (!tag)
        return 0;
    p = asn1_skip_hdr_100c0((unsigned char *)tag);
    memcpy_thunk(&out[8], p, 4u);
    v = out[8];
    out[8] = (v >> 24) | ((v & 0x00FF0000u) >> 8) | ((v & 0x0000FF00u) << 8) | (v << 24);
    if (tlv_read_len(tag) > 4u) {
        p = asn1_skip_hdr_100c0((unsigned char *)tag) + 4u;
        memcpy_thunk(&out[9], p, 4u);
        v = out[9];
        out[9] = (v >> 24) | ((v & 0x00FF0000u) >> 8) | ((v & 0x0000FF00u) << 8) | (v << 24);
    } else {
        out[9] = 0u;
    }
    return 1;
}

/* 0x00010620: parse version/flag/extra TLV tags 0x8020, 0x10, 0x8220. */
int tlv_parse_version_flags(const unsigned char *data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag = tlv_find_tag(data, len, 0x8020u);
    const unsigned char *next;

    if (tag) {
        const char *p = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int l = tlv_read_len(tag);
        unsigned int v = version_parse_dotted(p, l);
        out[18] = v;
        out[19] = v;
        next = tlv_next_entry(tag, len - (unsigned int)(tag - data));
        if (next) {
            const unsigned char *tag2 = tlv_find_tag(next, len - (unsigned int)(next - data), 0x8020u);
            if (tag2) {
                const char *p2 = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag2);
                unsigned int l2 = tlv_read_len(tag2);
                out[19] = version_parse_dotted(p2, l2);
            }
        }
    }
    tag = tlv_find_tag(data, len, 0x10u);
    if (tag) {
        int r = tlv_read_uint(tag, &out[20]);
        if (!r)
            return 0;
    }
    tag = tlv_find_tag(data, len, 0x8220u);
    if (tag) {
        const char *p = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int l = tlv_read_len(tag);
        out[21] = version_parse_dotted(p, l);
    }
    return 1;
}

/* 0x00010CBC: initialize and populate 132-byte TLV descriptor struct. */
int tlv_init_header_desc(unsigned int data, unsigned int len, unsigned int *out)
{
    int rc = 0;

    memset(out, 0, 132u);
    out[10] = data;
    out[11] = len;
    tlv_read_str_8040(data, len, (unsigned char *)out);
    if (tlv_parse_u32_pair_8080(data, len, out)
        && asn1_decode_80a0(data, len, out)
        && tlv_parse_version_flags(data, len, out)
        && tlv_collect_tags_8010((const unsigned char *)data, len, (unsigned char *)out)) {
        tlv_read_tag_80e0((const unsigned char *)data, len, (unsigned char *)out);
        rc = 1;
    }
    return rc;
}

/* 0x00010498: extract and right-trim ASCII field from TLV tag 0x8040. */
void tlv_read_str_8040(unsigned int data, unsigned int len, unsigned char *out)
{
    unsigned char *dst = out + 112u;
    const unsigned char *tag;

    memset(dst, 0, 17u);
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8040u);
    if (tag) {
        unsigned int n = tlv_read_len(tag);
        if (n > 16u)
            n = 16u;
        memcpy_thunk(dst, asn1_skip_hdr_100c0((unsigned char *)tag), n);
        {
            unsigned char *p = out + 112u + n;
            while (n-- != 0u) {
                if (p[-1] != ' ')
                    break;
                *--p = 0u;
            }
        }
    } else {
        dst[0] = '?';
    }
}

/* 0x00010D74: parse full TLV header descriptor via tlv_init_header_desc and sub-tags. */
int tlv_parse_header_desc(unsigned int data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag;

    if (!tlv_init_header_desc(data, len, out))
        return 0;
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8000u);
    if (!tag)
        return 0;
    out[0] = asn1_hdr_len_1007c(tag) + tlv_read_len(tag) + 2u;
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8200u);
    if (tag) {
        out[6] = tlv_read_len(tag);
        out[5] = (unsigned int)asn1_skip_hdr_100c0((unsigned char *)tag) - data;
    } else {
        out[5] = 0u;
        out[6] = 0u;
    }
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8210u);
    if (tag) {
        const unsigned char *p = asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int v;
        memcpy_thunk(&out[7], p, 4u);
        v = out[7];
        out[7] = (v >> 24) | ((v & 0x00FF0000u) >> 8) | ((v & 0x0000FF00u) << 8) | (v << 24);
    } else {
        out[7] = 0u;
    }
    if (out[6] == 0u) {
        tag = tlv_find_tag((const unsigned char *)data, len, 0x8070u);
        if (!tag)
            return 0;
        out[3] = tlv_read_len(tag);
        out[1] = (unsigned int)asn1_skip_hdr_100c0((unsigned char *)tag) - data;
    } else {
        unsigned int off = out[6] + out[5] + 6u;
        out[3] = out[0] - off;
        out[1] = off;
    }
    out[10] = data;
    out[11] = out[6] == 0u ? out[1] : out[5];
    return 1;
}

/* 0x000107A4: verify signed TLV certificate/header with SHA-256 and RSA key table. */
int tlv_verify_cert_header(int expected_tag, unsigned int data, unsigned int len)
{
    volatile unsigned int guard = g_var_ec00;
    unsigned int hash_len = 32u;
    unsigned char ctx[72];
    unsigned char hash[32];
    int ok = 0;
    int tag_val = (int)read_be16_mask_100d8((const unsigned char *)data);

    if (tag_val == expected_tag) {
        if (tlv_next_entry((const unsigned char *)data, len)) {
            const unsigned char *end = tlv_next_entry((const unsigned char *)data, len);
            const unsigned char *sig_tlv = tlv_find_tag((const unsigned char *)data, len, 656u);
            if (sig_tlv) {
                unsigned short sig_len = (unsigned short)tlv_read_len(sig_tlv);
                if (tlv_next_entry(sig_tlv, len - ((unsigned int)sig_tlv - data)) != 0) {
                    const unsigned char *sig = asn1_skip_hdr_100c0((unsigned char *)sig_tlv);
                    const unsigned char *key;
                    if (stub_zero_df6c() == 0 && tag_val == 832) {
                        const unsigned char *inner = asn1_skip_hdr_100c0((unsigned char *)data);
                        unsigned short inner_len = (unsigned short)tlv_read_len((const unsigned char *)data);
                        const unsigned char *idx_tlv = tlv_find_tag(inner, inner_len, 624u);
                        unsigned int idx = 0u;
                        if (idx_tlv && tlv_read_len(idx_tlv) == 1u)
                            idx = *asn1_skip_hdr_100c0((unsigned char *)idx_tlv);
                        key = auth_get_entry(idx);
                        if (!key)
                            goto done;
                    } else {
                        key = auth_get_root_table();
                    }
                    {
                        unsigned short key_len = auth_entry_size();
                        sha256_reset_153c(ctx);
                        sha256_update(ctx, (const unsigned char *)data, (unsigned int)end - data);
                        sha256_final(ctx, hash, &hash_len);
                        ok = ((signed char)crypto_verify_sig_sizes((unsigned int)hash, (unsigned short)hash_len, (unsigned int)sig, sig_len, (unsigned int)key, key_len) >= 0);
                    }
                }
            }
        }
    }
done:
    if (guard != g_var_ec00)
        panic_code_16();
    return ok;
}

/* 0x00010958: verify signed firmware image hash and RSA signature against TLV table. */
int tlv_verify_signed_image(unsigned int a0, unsigned int a1, unsigned int data, unsigned int data_len, struct ImgVerifyCtx ctx)
{
    volatile unsigned int guard = g_var_ec00;
    unsigned int hash_len = 32u;
    unsigned char sha_ctx[72];
    unsigned char hash[32];
    unsigned int buf1 = ctx.w[6];
    unsigned int len1 = ctx.w[7];
    unsigned int tlv_buf = ctx.w[8];
    unsigned int tlv_len = ctx.w[9];
    unsigned int preset_hash = ctx.w[10];
    unsigned int key = ctx.w[11];
    unsigned short key_len = (unsigned short)ctx.w[12];
    unsigned char pct_start = (unsigned char)ctx.w[29];
    unsigned char pct_end = (unsigned char)ctx.w[30];
    void (*progress_cb)(unsigned short) = (void (*)(unsigned short))ctx.w[31];
    const unsigned char *sig_tlv;
    unsigned short sig_len;
    const unsigned char *sig_ptr;
    unsigned int use_key;
    unsigned short use_key_len;
    int rc = 0;

    (void)a0;
    (void)a1;
    sig_tlv = tlv_find_tag((const unsigned char *)tlv_buf, tlv_len, 656u);
    if (sig_tlv == 0 || tlv_next_entry(sig_tlv, tlv_buf + tlv_len - (unsigned int)sig_tlv) == 0)
        goto out;
    sig_len = (unsigned short)tlv_read_len(sig_tlv);
    sig_ptr = asn1_skip_hdr_100c0((unsigned char *)sig_tlv);
    if (key == 0u)
        goto out;
    if (stub_zero_df6c() != 0) {
        use_key = key;
        use_key_len = key_len;
    } else {
        const unsigned char *ktlv = tlv_find_tag((const unsigned char *)tlv_buf, tlv_len, 832u);
        unsigned int rem;

        if (ktlv == 0)
            goto out;
        rem = tlv_len - ((unsigned int)ktlv - tlv_buf);
        if (tlv_verify_cert_header(832, (unsigned int)ktlv, rem) == 0)
            goto out;
        use_key = (unsigned int)tlv_find_subtag_2a0(ktlv, (unsigned short)rem, &use_key_len);
    }
    if (preset_hash != 0u) {
        memcpy_thunk(hash, (const void *)preset_hash, hash_len);
        if (progress_cb != 0)
            progress_cb(pct_end);
        rc = ((int)crypto_verify_sig_sizes((unsigned char *)hash, (unsigned short)hash_len, (unsigned char *)sig_ptr, sig_len, (unsigned char *)use_key, use_key_len) >= 0);
    } else {
        unsigned int rem = data_len;
        unsigned int ptr = data;
        int sh_rc;

        sha256_reset_153c(sha_ctx);
        sh_rc = sha256_update(sha_ctx, (const unsigned char *)buf1, len1);
        while (sh_rc == 0 && rem != 0u) {
            unsigned short chunk = (rem >= 0x8000u) ? 0x8000u : (unsigned short)rem;

            rem -= chunk;
            sh_rc = sha256_update(sha_ctx, (const unsigned char *)ptr, chunk);
            if (progress_cb != 0) {
                unsigned short p = (unsigned short)(((data_len - rem) * (unsigned int)(pct_end - pct_start)) / data_len);

                progress_cb((unsigned short)(p + pct_start));
            }
            ptr += chunk;
        }
        if (sh_rc == 0 && sha256_final(sha_ctx, hash, &hash_len) == 0)
            rc = ((int)crypto_verify_sig_sizes((unsigned char *)hash, (unsigned short)hash_len, (unsigned char *)sig_ptr, sig_len, (unsigned char *)use_key, use_key_len) >= 0);
    }
out:
    if (guard != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x00010300: match ASN.1 tag 0x80A0 and decode into obj+0x44. */
int asn1_decode_80a0(const void *a, const void *b, unsigned char *obj)
{
    int r = tlv_find_tag(a, b, 0x80A0u);
    if (!r) {
        *(unsigned int *)(obj + 0x44) = 0xFFFFFFFFu;
        return 1;
    }
    return tlv_read_uint(r, (unsigned int *)(obj + 0x44)) != 0;
}

/* 0x0000FE58: print Boot ROM banner, version, build date, and key mode. */
void boot_print_banner_info(void)
{
    call_8264_flag("\n\n\n\r");
    call_8264_flag(boot_stage_banner());
    call_8264_flag("(");
    call_8264_flag(boot_get_version_str());
    call_8264_flag(")\r\n");
    call_8264_flag(boot_print_banner());
    call_8264_flag(g_boot_100_msg);
    call_8264_flag(get_build_date_str());
    call_8264_flag("\r\n\r\n");
    if (auth_is_dev_mode())
        call_8264_flag("Using developer keys.\r\n");
    else
        call_8264_flag("Using production keys.\r\n");
    call_8264_flag(g_boot_100_msg);
}

