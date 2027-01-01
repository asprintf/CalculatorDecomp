/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Load boot images from NAND and jump to them. */

#include "startup.h"
#include "boot_image.h"
#include "app_init.h"
#include "decompress.h"
#include "boot.h"
#include "libc.h"
#include "model.h"
#include "nand_client.h"
#include "nand_parts.h"
#include "nucleus/nucleus.h"
#include "sys_stubs.h"
#include "tlv.h"
#include "uart.h"
#include "xmodem.h"


/* return 1 if this code was linked to run from SDRAM. */
int boot_runs_from_sdram(void)
{
    return (unsigned int)boot_runs_from_sdram > (unsigned int)g_sdram_base;
}

void call_fn_ptr(void (*fn)(void))
{
    fn();
}

/* print boot timing summary, sleep, mask IRQs, and jump to image. */
void boot_jump_to_image(const char *hdr)
{
    console_printf("\r\nBOOT: loading complete (%d", nu_elapsed_ticks());
    if (hdr) {
        console_printf(" ticks), launching <%s> image.\r\n", hdr + 112);
    } else {
        console_printf(" ticks), launching image.\r\n");
    }
    boot_save_load_time();
    boot_before_jump_hook();
    TCC_Task_Sleep(10u);
    TCT_Control_Interrupts((unsigned int)-1);
    thunk_wdog_disable_b();
}

/* load partition header/image via e8bc, verify via e6a4, and jump. */
void boot_load_and_exec_part(unsigned int part, const char *name, unsigned int cb)
{
    unsigned char hdr[132];

    if (nand_part_load_image(part, hdr, cb) != 0) {
        unsigned short *led = (unsigned short *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
        led[7] = 2u;
        boot_jump_to_image((unsigned int *)hdr);
        led = (unsigned short *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
        led[7] = 3u;
        call_fn_ptr(*(void (**)(void))(hdr + 32));
    } else {
        console_printf("Error reading/validating from %s partition\r\n", name);
    }
}

int boot_load_nand_image(unsigned int src, unsigned int *hdr_out, unsigned int cb)
{
    struct FwImgHdr *hdr = (struct FwImgHdr *)hdr_out;
    unsigned int max_addr;
    unsigned int max_size;
    const unsigned char *cert;
    unsigned int off;

    if (nand_read_skip_bad(g_sdram_base, 0x4000, src, 0u, 0u, 0) == 0)
        return 0;
    if (tlv_parse_header_desc(g_sdram_base, 0x4000u, (unsigned int *)hdr) == 0)
        return 0;
    if (boot_get_stage() != 0) {
        max_addr = 0x13E00000u;
        max_size = 0xA402FCACu;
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
    if (tlv_match_model_id((const unsigned char *)hdr) == 0)
        return 0;
    hdr->certs_len = 2048u;
    hdr->certs = g_sdram_base + hdr->data_len;
    hdr->prefix = g_sdram_base + hdr->data_len + 3072u;
    hdr->data = g_sdram_base;
    memcpy((void *)hdr->prefix, g_sdram_base, hdr->prefix_len);
    memset(g_sdram_base, 0, 0x4000u);
    if (nand_read_skip_bad((unsigned char *)hdr->data, hdr->data_len + hdr->certs_len, src + hdr->payload_off, 0u, 20u, cb) == 0)
        return 0;
    cert = tlv_find_tag(hdr->certs, hdr->certs_len, 832u);
    if (cert == 0)
        return 0;
    off = (unsigned int)(cert - hdr->certs);
    if (tlv_verify_cert_header(832, cert, hdr->certs_len - off) == 0)
        return 0;
    hdr->key = tlv_find_subtag_2a0(cert, (unsigned short)(hdr->certs_len - off), (unsigned short *)&hdr->key_len);
    if (tlv_verify_signed_image(*hdr, 20u, (hdr->flags & 5u) ? 60u : 100u, (void (*)(unsigned short))cb) == 0) {
        memset((void *)hdr->data, 0, hdr->data_len);
        memset((void *)hdr->prefix, 0, hdr->prefix_len);
        memset((void *)hdr->certs, 0, hdr->certs_len);
        return 0;
    }
    if (hdr->flags & 4u) {
        memset((void *)hdr->data, 0, hdr->data_len);
    } else if (hdr->flags & 1u) {
        boot_decompress_image(hdr, 60u, 100u, (void (*)(unsigned short))cb);
        memset((void *)hdr->data, 0, hdr->data_len);
    } else {
        memcpy((void *)hdr->load_addr, hdr->data, hdr->data_len);
        memset((void *)hdr->data, 0, hdr->data_len);
    }
    return 1;
}

int nand_part_load_image(unsigned int a, unsigned int b, unsigned int c)
{
    return boot_load_nand_image(nand_part_cmd_get_start(a), (unsigned int *)b, c);
}

int nand_part_write(unsigned int a, unsigned int b, unsigned int c)
{
    unsigned int v = nand_part_cmd_get_start(a);
    return nand_write_skip_bad((const unsigned char *)b, c, v);
}

int nand_part_erase(unsigned int a)
{
    unsigned int v = nand_part_cmd_get_blocks(a);
    return nand_erase_good_blocks(nand_part_cmd_get_start(a), v);
}

/* print NAND geometry info. */
void nand_print_info(void)
{
    unsigned int total = nand_get_block_size();
    unsigned int count = nand_get_block_count();
    unsigned int f28 = nand_get_name();
    console_printf("NAND Flash ID: %s (%d MB)\r\n", f28, ((total >> 10) * count) >> 10);
}
