#ifndef DECOMPRESS_H
#define DECOMPRESS_H

/* Decompress a boot image: a header word, a table of 64 halfwords, then a bit stream. */

struct DecompState;
struct FwImgHdr;

void boot_decompress_image(struct FwImgHdr *hdr, unsigned short pct_start, unsigned short pct_end, void (*progress_cb)(unsigned short));
void decomp_write_halfwords(struct DecompState *s);
void decomp_feed_header(struct DecompState *s, unsigned char byte);
void decomp_feed_data(struct DecompState *s, unsigned int byte);

#endif /* DECOMPRESS_H */
