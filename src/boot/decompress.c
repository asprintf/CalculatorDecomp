/* CFLAGS: -Os -fstack-protector */
/* Decompress a boot image: a header word, a table of 64 halfwords, then a bit stream. */

#include "decompress.h"
#include "battery.h"
#include "tlv.h"

struct DecompState {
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

struct DecompProgress {
    unsigned int read;
    unsigned int since_report;
};

extern struct DecompProgress g_decomp_progress;

/* decompress an image to its load address, reporting progress between pct_start and pct_end. */
void boot_decompress_image(struct FwImgHdr *hdr, unsigned short pct_start, unsigned short pct_end,
                       void (*progress_cb)(unsigned short))
{
    struct DecompState state;
    const unsigned char *p = hdr->data;
    const unsigned char *end = hdr->data + hdr->data_len;

    decomp_init((unsigned int *)&state, hdr->load_addr);

    /* Header word and table first. */
    while (state.full == 0u) {
        decomp_feed_header(&state, *p++);
        g_decomp_progress.read++;
    }

    while (p < end) {
        decomp_feed_data(&state, *p++);
        if (progress_cb != 0) {
            g_decomp_progress.since_report++;
            g_decomp_progress.read++;
            if (g_decomp_progress.since_report > 16384u) {
                unsigned short pct = g_decomp_progress.read * (pct_end - pct_start) / hdr->data_len;

                pct += pct_start;
                progress_cb(pct);
                g_decomp_progress.since_report = 0u;
            }
        }
    }
    decomp_finish();
    hdr->stream_hdr = state.hdr;
    if (progress_cb != 0)
        progress_cb(pct_end);
}

/* decode as many halfwords as the collected bits allow: 0 + 6 bits is a table index, 1 + 16 bits is the
   value itself. */
void decomp_write_halfwords(struct DecompState *s)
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

/* take one byte of the header: 4 bytes of header word, then the table of 64 halfwords. */
void decomp_feed_header(struct DecompState *s, unsigned char byte)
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

/* take one byte of the bit stream. */
void decomp_feed_data(struct DecompState *s, unsigned int byte)
{
    s->bits = (unsigned short)(s->bits + 8u);
    s->acc = (s->acc << 8) + byte;
    s->pushed++;
    decomp_write_halfwords(s);
}
