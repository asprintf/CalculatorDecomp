/* CFLAGS: -Os -fstack-protector */
/* Load boot images from NAND: unlike the boot ROM's, they can be encrypted or zipped. */

#include "boot_image.h"
#include "image_crypt.h"
#include "auth_tables.h"
#include "boot.h"
#include "decompress.h"
#include "drv.h"
#include "libc.h"
#include "nand_client.h"
#include "startup.h"
#include "sys_stubs.h"
#include "tlv.h"

/* slot of the AES key for boot images. */
int boot_image_key_slot(void)
{
    return auth_is_dev_mode() ? 40 : 39;
}

/* start value of the AES counter: made from the serial numbers of the chip, the clock and the serial port. */
unsigned long long boot_image_nonce(void)
{
    unsigned long long nonce;
    unsigned int serial, rtc;

    if (auth_is_dev_mode()) {
        nonce = 0xFFB121E11D000010ull;
    } else {
        serial = 0;
        rtc = 0;
        nonce = *(volatile unsigned int *)0x900A0000u << 8;
        drv_get_periph_id(drv_open(7, -1), &serial);
        drv_get_periph_id(drv_open(5, -1), &rtc);
        nonce += (unsigned long long)(rtc ^ (serial << 2)) << 32;
    }
    return nonce;
}

/* decrypt the image in place and cut off the padding: an 'E' followed by any other bytes. */
void boot_decrypt_image(struct FwImgHdr *hdr)
{
    int slot = boot_image_key_slot();

    aes_ctr_crypt(slot, boot_image_nonce(), hdr->data, (void *)hdr->data, hdr->data_len);
    while (hdr->data_len && hdr->data[hdr->data_len - 1] != 'E') {
        ((unsigned char *)hdr->data)[hdr->data_len - 1] = 0;
        hdr->data_len--;
    }
    if (hdr->data_len) {
        ((unsigned char *)hdr->data)[hdr->data_len - 1] = 0;
        hdr->data_len--;
    }
}

void boot_unzip_image(struct FwImgHdr *hdr, unsigned short pct_start, unsigned short pct_end, void (*progress_cb)(unsigned short))
{
    (void)pct_start;
    hdr->stream_hdr = zip_mem_file_size(hdr->data, hdr->data_len, "image.bin");
    zip_mem_read_file(hdr->data, hdr->data_len, "image.bin", (void *)hdr->load_addr, hdr->stream_hdr);
    if (progress_cb)
        progress_cb(pct_end);
}

int boot_load_nand_image(unsigned int src, struct FwImgHdr *hdr, void (*progress_cb)(unsigned short))
{
    unsigned int max_addr;
    unsigned int max_size;
    const unsigned char *cert;
    unsigned int off;

    if (nand_read_skip_bad(g_sdram_base, 0x4000, src, 0u, 0u, 0) == 0)
        return 0;
    if (tlv_parse_header_desc(g_sdram_base, 0x4000u, hdr) == 0)
        return 0;
    if (boot_get_stage() != 0) {
        max_addr = 0x13E00000u;
        max_size = (unsigned int)g_image_start;
    } else {
        max_addr = 0x11E00000u;
        max_size = 0x00C00000u;
    }
    if (hdr->load_addr < (unsigned int)g_sdram_base || hdr->load_addr > max_addr)
        return 0;
    if (hdr->data_len + hdr->certs_len > max_size)
        return 0;
    if (hdr->payload_off > 0x4000u)
        return 0;
    if (tlv_match_model_id(hdr) == 0)
        return 0;
    hdr->certs_len = 2048u;
    hdr->certs = g_sdram_base + hdr->data_len;
    hdr->prefix = g_sdram_base + hdr->data_len + 3072u;
    hdr->data = g_sdram_base;
    memcpy((void *)hdr->prefix, g_sdram_base, hdr->prefix_len);
    memset(g_sdram_base, 0, 0x4000u);
    if (nand_read_skip_bad((unsigned char *)hdr->data, hdr->data_len + hdr->certs_len, src + hdr->payload_off, 0u, 20u, progress_cb) == 0)
        return 0;
    cert = tlv_find_tag(hdr->certs, hdr->certs_len, 832u);
    if (cert == 0)
        return 0;
    off = (unsigned int)(cert - hdr->certs);
    if (tlv_verify_cert_header(832, cert, hdr->certs_len - off) == 0)
        return 0;
    hdr->key = tlv_find_subtag_2a0(cert, (unsigned short)(hdr->certs_len - off), (unsigned short *)&hdr->key_len);
    if (tlv_verify_signed_image(*hdr, 20u, (hdr->flags & 5u) ? 60u : 100u, progress_cb) == 0) {
        memset((void *)hdr->data, 0, hdr->data_len);
        memset((void *)hdr->prefix, 0, hdr->prefix_len);
        memset((void *)hdr->certs, 0, hdr->certs_len);
        return 0;
    }
    if (hdr->flags & 8u)
        boot_decrypt_image(hdr);
    if (hdr->flags & 4u) {
        boot_unzip_image(hdr, 60u, 100u, progress_cb);
        memset((void *)hdr->data, 0, hdr->data_len);
    } else if (hdr->flags & 1u) {
        boot_decompress_image(hdr, 60u, 100u, progress_cb);
        memset((void *)hdr->data, 0, hdr->data_len);
    } else {
        memcpy((void *)hdr->load_addr, hdr->data, hdr->data_len);
        memset((void *)hdr->data, 0, hdr->data_len);
    }
    return 1;
}
