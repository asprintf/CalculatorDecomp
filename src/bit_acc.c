/* CFLAGS: -Os -fno-strict-aliasing */
/* Bit accumulator / 16-bit stream codec (0x0000EF94..0x0000F0F0). */

#include "rom_misc.h"
#include "tlv.h"

extern unsigned int g_enc_cnt_d4dc[];

struct BitAcc {
    unsigned int hdr;          /* +0x00 */
    unsigned int pushed;       /* +0x04 */
    unsigned short lut[64];    /* +0x08..+0x87 */
    unsigned short *out;       /* +0x88 */
    unsigned int full;         /* +0x8C */
    unsigned int phase;        /* +0x90 */
    unsigned int bcnt;         /* +0x94 */
    unsigned short idx;        /* +0x98 */
    unsigned short bits;       /* +0x9A */
    unsigned int acc;          /* +0x9C */
};

/* 0x0000EF94: flush bit accumulator in state struct into u16 output stream. */
void bit_acc_flush_u16(struct BitAcc *s)
{
    unsigned char top_clear;
    unsigned short n;
    unsigned int idx;
    unsigned char shift;
    unsigned short val;
    int top;

    top = s->bits - 1;
    top_clear = ((s->acc >> top) ^ 1) & 1;
    while ((top_clear && s->bits > 6) || s->bits > 16) {
        if (top_clear && (n = s->bits) > 6) {
            /* 0 + 6-bit index: table entry */
            shift = n - 7;
            idx = (s->acc >> shift) & 0x3F;
            s->bits = n - 7;
            *s->out++ = s->lut[idx];
        } else if ((n = s->bits) > 16) {
            /* 1 + 16-bit literal, stored byte-swapped */
            shift = n - 17;
            val = s->acc >> shift;
            s->bits = n - 17;
            *s->out++ = (unsigned short)((val >> 8) | (val << 8));
        }
        top = s->bits - 1;
        top_clear = ((s->acc >> top) ^ 1) & 1;
    }
}

/* 0x0000F048: feed one byte into 4-byte header then 64-entry u16 block buffer. */
void bit_acc_feed_byte(struct BitAcc *s, unsigned char byte)
{
    if (s->phase != 0u) {
        s->lut[s->idx] <<= 8;
        s->lut[s->idx] += byte;
        if (++s->bcnt == 2u) {
            s->lut[s->idx] = (unsigned short)((s->lut[s->idx] >> 8) | (s->lut[s->idx] << 8));
            s->bcnt = 0u;
            s->idx++;
            if (s->idx == 64u)
                s->full = 1u;
        }
    } else {
        s->hdr = (s->hdr << 8) + byte;
        if (++s->bcnt == 4u) {
            s->phase = 1u;
            s->bcnt = 0u;
        }
    }
}

/* 0x0000F0F0: push byte into bit accumulator struct and flush via 0xEF94. */
void bit_acc_push_f0f0(struct BitAcc *s, unsigned int byte)
{
    s->bits = (unsigned short)(s->bits + 8u);
    s->acc = (s->acc << 8) + byte;
    s->pushed++;
    bit_acc_flush_u16(s);
}

/* 0x0000E7C0: run a firmware payload through the bit accumulator into its load address. */
void bit_encode_stream(struct FwImgHdr *hdr, unsigned short pct_start, unsigned short pct_end,
                       void (*progress_cb)(unsigned short))
{
    struct BitAcc state;
    const unsigned char *p = hdr->data;
    const unsigned char *end = hdr->data + hdr->data_len;

    zero_160_set_88((unsigned int *)&state, hdr->load_addr);

    /* Header word and table first. */
    while (state.full == 0u) {
        bit_acc_feed_byte(&state, *p++);
        g_enc_cnt_d4dc[0]++;
    }

    while (p < end) {
        bit_acc_push_f0f0(&state, *p++);
        if (progress_cb != 0) {
            g_enc_cnt_d4dc[1]++;
            g_enc_cnt_d4dc[0]++;
            if (g_enc_cnt_d4dc[1] > 16384u) {
                unsigned short pct = g_enc_cnt_d4dc[0] * (pct_end - pct_start) / hdr->data_len;

                pct += pct_start;
                progress_cb(pct);
                g_enc_cnt_d4dc[1] = 0u;
            }
        }
    }
    nop_f120();
    hdr->stream_hdr = state.hdr;
    if (progress_cb != 0)
        progress_cb(pct_end);
}
