/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* PTT Data driver (25): boot data kept in the PTT area, with client wrappers. */

#include "ptt_data.h"
#include "drv.h"
#include "libc.h"
#include "nand_client.h"
#include "nand_parts.h"

/* One entry of the boot data log in the PTT area. */
struct NvLogEntry {
    unsigned short a, b;
    unsigned int c;
};

/* forget the cached handle of driver 25. */
void drv_clear_handle_25(void)
{
    g_drv_h_25 = 0;
}

void *drv_get_handle_25(void)
{
    if (!g_drv_h_25)
        g_drv_h_25 = drv_open(25, -1);
    return g_drv_h_25;
}

int drv_ioctl_25(struct DrvReq *req)
{
    void *h = drv_get_handle_25();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

/* drv25 read u16 (cmd 0x3EB). */
int drv25_read_u16_3eb(unsigned short *out)
{
    struct DrvReq req;
    struct {
        unsigned short a;
        unsigned short b;
        unsigned int c;
    } tmp;
    req.cmd = 0x3EBu;
    req.flags = 0;
    req.arg1 = (unsigned int)&tmp;
    drv_ioctl_25(&req);
    *out = tmp.a;
    return req.arg0;
}

/* drv25 write {u16 a, u16 b, u32 c} (cmd 0x3EA). */
int drv25_write_pkt(unsigned short a, unsigned short b, unsigned int c)
{
    struct DrvReq req;
    struct {
        unsigned short a;
        unsigned short b;
        unsigned int c;
    } pkt;
    req.cmd = 0x3EAu;
    req.flags = 0;
    req.arg1 = (unsigned int)&pkt;
    pkt.a = a;
    pkt.b = b;
    pkt.c = c;
    drv_ioctl_25(&req);
    return req.arg0;
}

unsigned int drv25_get_info_3e9(unsigned short *a1, unsigned short *a2, unsigned int *a3)
{
    struct DrvReq req;
    struct {
        unsigned short w0;
        unsigned short w1;
        unsigned int w2;
    } out;

    req.cmd = 0x3E9u;
    req.flags = 0;
    req.arg1 = (unsigned int)&out;
    drv_ioctl_25(&req);
    *a1 = out.w0;
    *a2 = out.w1;
    *a3 = out.w2;
    return req.arg0;
}

void drv25_cmd_3ec(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.flags = 0;
    drv_ioctl_25(&req);
}

/* zero an 8-byte {u16, u16, u32} nvlog entry. */
void zero_pair_struct(unsigned int *p)
{
    *(struct NvLogEntry *)p = (struct NvLogEntry){ 0, 0, 0 };
}

/* read last 8-byte entry from NAND log block or zero out. */
void nvlog_read_last(void *out)
{
    unsigned int base = drv24_get_u32_3e9(2u);
    int cur = nand_find_erased_page(base);
    unsigned int pos;

    if (cur == -1) {
        pos = base + drv_get_total_size() - drv_get_shift_size();
    } else if ((unsigned int)cur == base) {
        zero_pair_struct(out);
        return;
    } else {
        pos = (unsigned int)cur - drv_get_shift_size();
    }
    if (nand_read_units(pos, out, 8u) == 0)
        zero_pair_struct(out);
}

/* append 8-byte entry to NAND log block if changed. */
int nvlog_append_entry(void *cur_entry, const void *new_entry)
{
    unsigned int base;
    int pos;
    int r = memcmp(cur_entry, new_entry, 8u);

    if (r == 0)
        return r + 1;
    base = drv24_get_u32_3e9(2u);
    pos = nand_find_erased_page(base);
    if (pos == -1) {
        if (warn_12248(base) != 0)
            return 0;
        pos = (int)base;
    }
    if (nand_write_units((unsigned int)pos, new_entry, 8u) == 8) {
        memcpy(cur_entry, new_entry, 8u);
        return 1;
    }
    return 0;
}

/* dispatch ioctl requests (1, 7, 100..101, 1001..1004) for log driver. */
void nvlog_drv_ioctl(const unsigned int *drv, unsigned int *req)
{
    unsigned short *state = *(unsigned short **)(drv[7] + 76u);
    unsigned short *arg = (unsigned short *)req[4];

    req[2] = 0u;
    switch ((int)req[0]) {
    case 1:
    case 1004:
        nvlog_read_last(state);
        break;
    case 7:
    case 100:
    case 101:
        break;
    case 1001:
        req[3] = 0u;
        memcpy(arg, state, 8u);
        break;
    case 1002:
        req[3] = (unsigned int)nvlog_append_entry(state, arg);
        break;
    case 1003:
        req[3] = 0u;
        *arg = *state;
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}
