/* CFLAGS: -Os -fno-inline */
/* Driver manager: registration, open, close, commands and broadcasts. */

#include "drv.h"
#include "boot_info.h"
#include "console.h"
#include "dma.h"
#include "irq_table.h"
#include "libc.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "vic.h"

extern unsigned int g_verbose_log;
extern unsigned int g_var_8ba8;
extern unsigned int g_init_tbl_end;

/* handle driver-level ioctl commands (1, 2, 3, 110, 111, 120, 121). */
void Drv_Common_Ioctl(unsigned int *drv, unsigned int *req)
{
    unsigned int *ctx;
    unsigned int cmd;

    if (!req)
        return;
    if (!drv || !(ctx = (unsigned int *)drv[7])) {
        req[2] = (unsigned int)-4;
        return;
    }
    cmd = req[0];
    req[2] = (unsigned int)-51;
    switch ((int)cmd) {
    case 1u:
        if (ctx[0x74 / 4])
            ctx[0x80 / 4] = (unsigned int)drv;
        break;
    case 2u:
        ctx[0x10 / 4] = 0u;
        req[2] = 0u;
        break;
    case 3u:
        ctx[0x10 / 4] = 1u;
        req[2] = 0u;
        break;
    case 110u:
        ctx[0x50 / 4] = 0u;
        req[2] = 0u;
        break;
    case 111u:
        ctx[0x50 / 4] = 1u;
        req[2] = 0u;
        break;
    case 120u:
        if (ctx[0x84 / 4]) {
            volatile const unsigned int *buf = (volatile const unsigned int *)ctx[0x84 / 4];
            unsigned int b3 = buf[0xFFC / 4];
            unsigned int b2 = buf[0xFF8 / 4];
            unsigned int b1 = buf[0xFF4 / 4];
            unsigned int b0 = buf[0xFF0 / 4];
            req[3] = ((b3 << 24) | (b0 & 0xFFu)) | ((b2 & 0xFFu) << 16) | ((b1 & 0xFFu) << 8);
            req[2] = 0u;
        }
        break;
    case 121u:
        if (ctx[0x84 / 4]) {
            volatile const unsigned int *buf = (volatile const unsigned int *)ctx[0x84 / 4];
            unsigned int b3 = buf[0xFEC / 4];
            unsigned int b2 = buf[0xFE8 / 4];
            unsigned int b1 = buf[0xFE4 / 4];
            unsigned int b0 = buf[0xFE0 / 4];
            req[3] = ((b3 << 24) | (b0 & 0xFFu)) | ((b2 & 0xFFu) << 16) | ((b1 & 0xFFu) << 8);
            req[2] = 0u;
        }
        break;
    default:
        break;
    }
    if (req[0] != 1u) {
        if (ctx[0x0C / 4] == 0u)
            return;
    } else {
        if (ctx[0x0C / 4] != 0u)
            return;
    }
    if (ctx[0x70 / 4] != 0u && req[2] != 0u) {
        ((void (*)(unsigned int *, unsigned int *))ctx[0x70 / 4])(drv, req);
    }
}

/* count 4-byte entries in the driver table g_init_tbl_start. */
int get_init_table_count(void)
{
    return (int)(&g_init_tbl_end - &g_var_8ba8);
}

/* return address of driver list head pointer g_var_8ba8. */
struct DrvObj **get_var_8ba8_addr(void) { return (struct DrvObj **)&g_var_8ba8; }

struct DrvObj *drv_open(unsigned int id, unsigned int sub_id)
{
    struct DrvObj **tbl = get_var_8ba8_addr();
    int count = get_init_table_count();
    int i;

    for (i = 0; i < count; i++) {
        struct DrvObj *drv = tbl[i];
        if (id == drv->id &&
            (sub_id == 0xFFFFFFFFu || sub_id == (drv->sub_id & 0x7FFFFFFFu)) &&
            drv->is_open == 0 &&
            drv->open_fn(drv) != 0)
            return tbl[i];
    }
    return 0;
}

struct DrvObj *drv_open_active(unsigned int id, unsigned int sub_id)
{
    struct DrvObj **tbl = get_var_8ba8_addr();
    int count = get_init_table_count();
    int i;

    for (i = 0; i < count; i++) {
        struct DrvObj *drv = tbl[i];
        if (id == drv->id &&
            sub_id == drv->sub_id &&
            drv->is_open != 0 &&
            drv->open_fn(drv) != 0)
            return tbl[i];
    }
    return 0;
}

int drv_ioctl(struct DrvObj *drv, struct DrvReq *req)
{
    if (!drv)
        return -4;
    if (!req)
        return -15;
    if (!drv->nu_drv)
        return -51;
    return IOC_Request_Driver((unsigned int *)obj_get_name(drv), (unsigned int)req);
}

int drv_get_u32_79(struct DrvObj *drv, unsigned int *out)
{
    struct DrvReq req;
    int ret;

    req.cmd = 0x79u;
    ret = drv_ioctl(drv, &req);
    if (!out)
        return -15;
    if (ret == 0)
        *out = req.arg0;
    return ret;
}

int drv_get_u32_78(struct DrvObj *drv, unsigned int *out)
{
    struct DrvReq req;
    int ret;

    req.cmd = 0x78u;
    ret = drv_ioctl(drv, &req);
    if (!out)
        return -15;
    if (ret == 0)
        *out = req.arg0;
    return ret;
}

int drv_cmd_6e_6f(struct DrvObj *drv, int flag)
{
    struct DrvReq req;

    req.cmd = flag ? 0x6Fu : 0x6Eu;
    return drv_ioctl(drv, &req);
}

int drv_cmd_2_3(struct DrvObj *drv, int flag)
{
    struct DrvReq req;

    req.cmd = flag ? 3u : 2u;
    return drv_ioctl(drv, &req);
}

int drv_close(struct DrvObj *drv)
{
    struct DrvReq req;

    if (!drv)
        return -4;
    if (!drv->nu_drv)
        return 0;
    req.cmd = 7u;
    IOC_Request_Driver((unsigned int *)obj_get_name(drv), (unsigned int)&req);
    IOC_Delete_Driver((unsigned int *)obj_get_name(drv));
    drv->nu_drv = 0;
    return 0;
}

/* register and initialize a driver descriptor, logging OK/FAIL. */
int drv_register_and_init(unsigned int *drv, unsigned int arg1, unsigned int arg2)
{
    unsigned int req[10];
    int rc;

    if (!drv)
        return -4;
    if (!drv[0x6C / 4] || !drv[0x70 / 4])
        return -6;
    if (drv[3] != 0u)
        return 0;
    rc = IOC_Create_Driver((unsigned char *)(drv + 9), (const char *)drv[0x6C / 4],
                      (unsigned int)Drv_Common_Ioctl);
    if (rc != 0)
        return rc;
    drv[0x40 / 4] = (unsigned int)drv;
    drv[5] = arg1;
    drv[6] = arg2;
    drv[0x50 / 4] = g_verbose_log;
    drv[0x58 / 4] = g_misc_id.field_08;
    req[1] = 0u;
    req[7] = arg1;
    req[0] = 1u;
    req[4] = arg2;
    IOC_Request_Driver(drv + 9, (unsigned int)req);
    rc = (int)req[2];
    if (rc == 0) {
        drv[3] = 1u;
        console_puts_if_verbose("  OK         ");
    } else {
        IOC_Delete_Driver(drv + 9);
        console_puts_if_verbose("  FAIL       ");
    }
    console_puts_if_verbose((const char *)drv[0x6C / 4]);
    console_puts_if_verbose("\r\n");
    return rc;
}

/* query up to 50 drivers with command 0x67, returning max byte value. */
unsigned char Drv_Query_Max_Cmd67(void)
{
    unsigned int *ptrs[50];
    unsigned int req[10];
    unsigned int n = IOF_Established_Drivers();
    unsigned int max = 0;
    unsigned int i;

    if (n > 50u)
        n = 50u;
    n = IOF_Driver_Pointers((unsigned int *)ptrs, n);
    for (i = 0; i < n; i++) {
        unsigned int *drv = ptrs[i];
        unsigned int *vt = (unsigned int *)drv[7];
        if (vt[0x5C / 4]) {
            req[3] = 0u;
            req[0] = 0x67u;
            if (IOC_Request_Driver(drv, (unsigned int)req) == 0 && req[3] > max)
                max = req[3] & 0xFFu;
        }
    }
    return max;
}

/* broadcast 40-byte request to all registered drivers (forward or reverse). */
void Drv_Broadcast_Request(const void *req_in, int reverse)
{
    unsigned int *ptrs[50];
    unsigned int req[10];
    unsigned int n = IOF_Established_Drivers();
    unsigned int i;
    int idx;

    if (n > 50u)
        n = 50u;
    n = IOF_Driver_Pointers((unsigned int *)ptrs, n);
    idx = reverse ? (int)(n - 1u) : 0;
    for (i = 0; i < n; i++) {
        memcpy(req, req_in, 40u);
        IOC_Request_Driver(ptrs[idx], (unsigned int)req);
        if (!reverse)
            idx++;
        else
            idx--;
    }
}

void drv_11cb0_cmd_82(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x82u;
    req.arg0 = arg;
    Drv_Broadcast_Request(&req, 0);
}

void drv_11cb0_cmd_6e_6f(int flag)
{
    struct DrvReq req;
    req.cmd = flag ? 0x6Fu : 0x6Eu;
    Drv_Broadcast_Request(&req, 0);
}

/* invoke active init-table callbacks, then create DMA HISR. */
void init_table_run_callbacks(void)
{
    void **tbl = (void **)get_var_8ba8_addr();
    int count = get_init_table_count();
    int i;

    for (i = 0; i < count; i++) {
        unsigned int *obj = (unsigned int *)tbl[i];
        if (obj[3] != 0)
            ((void (*)(void *))obj[1])(obj);
    }
    dma_hisr_create();
}

/* probe and initialize all drivers in the registration table. */
void drv_init_all(void)
{
    unsigned int *tbl = (unsigned int *)get_var_8ba8_addr();
    int count = (int)get_init_table_count();
    int i;

    init_ec58_once();
    dma_hisr_init();
    for (i = 0; i < count; i++) {
        unsigned char *drv = (unsigned char *)tbl[i];
        if (*(unsigned int *)(drv + 16) == 0u
            && (*(int (**)(void *))(drv + 8))(drv) != 0) {
            unsigned int h0 = irq_table_get_handler(drv[96], 0u);
            unsigned int h1 = irq_table_get_handler(drv[97], 1u);
            (*(void (**)(void *, unsigned int, unsigned int))(drv + 0))(drv, h0, h1);
            drv_11cb0_cmd_82(*(unsigned int *)(drv + 100));
        }
    }
    if (g_verbose_log != 0u)
        boot_print_clocks();
    console_puts_if_verbose("Driver initialization complete.\r\n");
}
