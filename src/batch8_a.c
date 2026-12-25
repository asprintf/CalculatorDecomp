/* CFLAGS: -Os */
/* Clean-room batch 8a: BER/ASN.1 empty-string consume, ASN.1 object alloc,
 * bignum bit-length helpers, and Nucleus stream push/pop-slot wrappers. */

#include "nucleus/nucleus.h"

extern unsigned int nu_alloc_17af0(unsigned int size);
extern int highest_bit_u8_19ec0(int x);
extern int bn_bitlen_19f3c(unsigned int **bn);

/* Stream slot struct: +0x2BC holds an overflow flag past hist[12]. */
struct Stream8 {
    unsigned int val;        /* +0x000 */
    unsigned int pad[161];   /* +0x004..0x287 */
    unsigned int count;      /* +0x288 */
    unsigned int hist[12];   /* +0x28C..0x2BB */
    unsigned int overflow;   /* +0x2BC */
};

/* 0x00019088: consume a two-zero-byte "empty" marker from *pp when n > 1. */
int sub_00019088(unsigned char **pp, int n)
{
    if (n <= 0)
        return 1;
    if (n != 1) {
        unsigned char *s = *pp;
        if (s[0] == 0 && s[1] == 0) {
            *pp = s + 2;
            return 1;
        }
    }
    return 0;
}

/* 0x00019304: allocate a 16-byte ASN.1 object; on alloc failure record arg 0x1A2. */
void *sub_00019304(int a1)
{
    unsigned int *p = (unsigned int *)nu_alloc_17af0(16);
    if (!p) {
        ncs_set_5th_arg(13, 116, 33, "src/ncs_asn1_lib.c", 0x1a2);
    } else {
        p[1] = (unsigned int)a1;
        p[3] = 0;
        p[0] = 0;
        p[2] = 0;
    }
    return p;
}

/* 0x00019EE8: bit position of the highest non-zero byte of a 32-bit word (+24/16/8/0). */
int sub_00019EE8(unsigned int x)
{
    if (x >> 16) {
        if (x & 0xFF000000u)
            return highest_bit_u8_19ec0((int)(x >> 24)) + 24;
        return highest_bit_u8_19ec0((int)(x >> 16)) + 16;
    }
    if (x & 0xFF00u)
        return highest_bit_u8_19ec0((int)(x >> 8)) + 8;
    return highest_bit_u8_19ec0((int)x);
}

/* 0x00019F68: last word of a bignum array, or -1 when its bit length exceeds 32. */
int sub_00019F68(unsigned int **bn)
{
    if (bn_bitlen_19f3c(bn) > 32)
        return -1;
    {
        int n = (int)bn[1];
        int off = 4 * (n - 1);
        int res = 0;
        while (--n >= 0) {
            res = *(int *)((char *)bn[0] + off);
            off -= 4;
        }
        return res;
    }
}

/* 0x0001C74C: reserve the next 20-byte stream slot (val <= 31, count <= 12),
 * else latch the overflow flag at +0x2BC; always returns 0 on failure. */
int *sub_0001C74C(struct Stream8 *s)
{
    if ((int)s->count > 12 || (int)s->val > 31) {
        if (s->overflow == 0)
            s->overflow = 1;
        return 0;
    }
    {
        int *r = (int *)((char *)s + 4 + 20 * (int)s->val);
        s->val = s->val + 1;
        return r;
    }
}

/* 0x0001C798: pop the last pushed stream value back into val, clearing overflow. */
void sub_0001C798(struct Stream8 *s)
{
    if (s) {
        int nv;
        if (s->count == 0)
            ncs_stream_push((struct NcsStream *)s);
        nv = (int)s->count - 1;
        s->overflow = 0;
        s->count = (unsigned int)nv;
        if (nv <= 11)
            s->val = s->hist[nv];
    }
}
