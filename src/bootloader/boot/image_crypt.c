/* CFLAGS: -Os -fstack-protector */
/* Encrypted and zipped boot images, which the boot ROM cannot read. */

#include "image_crypt.h"
#include "auth_tables.h"
#include "drv.h"
#include "tlv.h"
#include "zip.h"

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
