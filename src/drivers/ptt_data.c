/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* PTT Data driver (25): boot data kept in the PTT area, with client wrappers. */

#include "ptt_data.h"
#include "drv.h"
#include "libc.h"
#include "nand_client.h"
#include "nand_parts.h"

/* One entry of the boot data log in the PTT area. */
struct PttEntry {
    unsigned short a, b;
    unsigned int c;
};

/* forget the cached driver handle. */
void ptt_clear_handle(void)
{
    g_ptt_handle = 0;
}

void *ptt_get_handle(void)
{
    if (!g_ptt_handle)
        g_ptt_handle = drv_open(25, -1);
    return g_ptt_handle;
}

int ptt_ioctl(struct DrvReq *req)
{
    void *h = ptt_get_handle();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

/* read the first field of the current entry. */
int ptt_cmd_read_first_u16(unsigned short *out)
{
    struct DrvReq req;
    struct {
        unsigned short a;
        unsigned short b;
        unsigned int c;
    } tmp;
    req.cmd = 0x3EBu;
    req.timeout = 0;
    req.arg1 = (unsigned int)&tmp;
    ptt_ioctl(&req);
    *out = tmp.a;
    return req.arg0;
}

/* write a new entry; returns 1 on success. */
int ptt_cmd_write_entry(unsigned short a, unsigned short b, unsigned int c)
{
    struct DrvReq req;
    struct {
        unsigned short a;
        unsigned short b;
        unsigned int c;
    } pkt;
    req.cmd = 0x3EAu;
    req.timeout = 0;
    req.arg1 = (unsigned int)&pkt;
    pkt.a = a;
    pkt.b = b;
    pkt.c = c;
    ptt_ioctl(&req);
    return req.arg0;
}

unsigned int ptt_cmd_read_entry(unsigned short *a1, unsigned short *a2, unsigned int *a3)
{
    struct DrvReq req;
    struct {
        unsigned short w0;
        unsigned short w1;
        unsigned int w2;
    } out;

    req.cmd = 0x3E9u;
    req.timeout = 0;
    req.arg1 = (unsigned int)&out;
    ptt_ioctl(&req);
    *a1 = out.w0;
    *a2 = out.w1;
    *a3 = out.w2;
    return req.arg0;
}

void ptt_cmd_reload(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.timeout = 0;
    ptt_ioctl(&req);
}

/* clear an entry. */
void ptt_clear_entry(unsigned int *p)
{
    *(struct PttEntry *)p = (struct PttEntry){ 0, 0, 0 };
}

/* read the newest entry from the log in flash, or clear it if there is none. */
void ptt_read_last_entry(void *out)
{
    unsigned int base = nand_part_cmd_get_start(2u);
    int cur = nand_find_erased_page(base);
    unsigned int pos;

    if (cur == -1) {
        pos = base + nand_get_block_size() - nand_get_page_size();
    } else if ((unsigned int)cur == base) {
        ptt_clear_entry(out);
        return;
    } else {
        pos = (unsigned int)cur - nand_get_page_size();
    }
    if (nand_read_units(pos, out, 8u) == 0)
        ptt_clear_entry(out);
}

/* append an entry to the log in flash if it changed, erasing the block when it is full. */
int ptt_append_entry(void *cur_entry, const void *new_entry)
{
    unsigned int base;
    int pos;
    int r = memcmp(cur_entry, new_entry, 8u);

    if (r == 0)
        return r + 1;
    base = nand_part_cmd_get_start(2u);
    pos = nand_find_erased_page(base);
    if (pos == -1) {
        if (nand_raw_erase_block(base) != 0)
            return 0;
        pos = (int)base;
    }
    if (nand_write_units((unsigned int)pos, new_entry, 8u) == 8) {
        memcpy(cur_entry, new_entry, 8u);
        return 1;
    }
    return 0;
}

/* commands of the PTT data driver. */
void ptt_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    unsigned short *state = (((struct Driver *)nu->info)->priv);
    unsigned short *arg = (unsigned short *)req->arg1;

    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
    case 1004:
        ptt_read_last_entry(state);
        break;
    case 7:
    case 100:
    case 101:
        break;
    case 1001:
        req->arg0 = 0u;
        memcpy(arg, state, 8u);
        break;
    case 1002:
        req->arg0 = (unsigned int)ptt_append_entry(state, arg);
        break;
    case 1003:
        req->arg0 = 0u;
        *arg = *state;
        break;
    default:
        req->status = -6;
        break;
    }
}
