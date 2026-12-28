/* CFLAGS: -Os */
/* Device manager: lookup/open, ioctl dispatch, close, and small helpers. */

#include "drv.h"
#include "fatal_err.h"
#include "libc.h"
#include "pmu.h"
#include "tlv.h"
#include "nucleus/nucleus.h"

extern unsigned int g_verbose_log;
extern unsigned int g_misc_id[];
extern const char g_boot_100_msg[];
#include "rom_misc.h"

/* 0x00011578 */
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

/* 0x00011604 */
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

/* 0x000119B4 */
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

/* 0x000119F4 */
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

/* 0x00011A34 */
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

/* 0x00011A74 */
int drv_cmd_6e_6f(struct DrvObj *drv, int flag)
{
    struct DrvReq req;

    req.cmd = flag ? 0x6Fu : 0x6Eu;
    return drv_ioctl(drv, &req);
}

/* 0x00011AA0 */
int drv_cmd_2_3(struct DrvObj *drv, int flag)
{
    struct DrvReq req;

    req.cmd = flag ? 3u : 2u;
    return drv_ioctl(drv, &req);
}

/* 0x00011ACC */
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

/* 0x000064FC */
void pmu_setup_8_c00(void)
{
    volatile unsigned int *reg = (volatile unsigned int *)0x90140008u;
    mmio_bic_locked(reg, 0xC00u);
    mmio_orr_locked(reg, 0x01000000u);
}

/* 0x00006524 */
void pmu_setup_8_3000(void)
{
    volatile unsigned int *reg = (volatile unsigned int *)0x90140008u;
    mmio_bic_locked(reg, 0x3000u);
    mmio_orr_locked(reg, 0x01000000u);
}


/* 0x0000FDD0 */
int boot_get_version_if_mode5(void)
{
    if (stub_zero_df6c() == 5)
        return boot_get_version_u32();
    return 0;
}

extern unsigned int g_init_array_start;
extern unsigned int g_var_8ba8;

/* 0x00009658: invoke function pointers in [0xA4028B9C..0xA4028BA8). */
void run_init_array(void)
{
    void (**fn)(void) = (void (**)(void))&g_init_array_start;
    void (**end)(void) = (void (**)(void))&g_var_8ba8;

    while (fn < end) {
        (*fn)();
        fn++;
    }
}

/* 0x00007F70: configure object buffer/size under Nucleus protection lock. */
int RingBuf_Init(unsigned int *obj, unsigned int a2, unsigned int a3)
{
    if (!a2 || !a3)
        return -11;
    TCT_Protect(obj);
    obj[2] = a2;
    obj[3] = a3;
    obj[4] = 0;
    obj[5] = 0;
    obj[6] = 0;
    TCT_Unprotect();
    return 0;
}

/* 0x00007E7C: pop one byte from ring buffer under TCT_Protect. */
int RingBuf_Pop(unsigned int *rb, unsigned char *out)
{
    int rc;

    TCT_Protect(rb);
    if ((int)rb[6] > 0) {
        rc = 0;
        *out = ((const unsigned char *)rb[2])[rb[4]];
        rb[4] = (rb[4] + 1u) % rb[3];
        rb[6]--;
    } else {
        rc = -51;
    }
    TCT_Unprotect();
    return rc;
}

/* 0x00007EDC: push one byte into ring buffer under TCT_Protect. */
int RingBuf_Push(unsigned int *rb, unsigned char byte)
{
    int rc;

    TCT_Protect(rb);
    if (rb[6] < rb[3]) {
        rc = 0;
        ((unsigned char *)rb[2])[rb[5]] = byte;
        rb[5] = (rb[5] + 1u) % rb[3];
        rb[6]++;
    } else {
        rc = -51;
    }
    TCT_Unprotect();
    return rc;
}


/* 0x00011CB0: broadcast 40-byte request to all registered drivers (forward or reverse). */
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
        memcpy_thunk(req, req_in, 40u);
        IOC_Request_Driver(ptrs[idx], (unsigned int)req);
        if (!reverse)
            idx++;
        else
            idx--;
    }
}

/* 0x00011C28: query up to 50 drivers with command 0x67, returning max byte value. */
unsigned int Drv_Query_Max_Cmd67(void)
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


/* 0x000096D0: record start tick and arg, configure fatal hooks, create Main task. */
void Application_Initialize(unsigned int arg)
{
    struct AppBase {
        unsigned int tick;
        unsigned char tcb[0xA8];
        unsigned char stack[0x2000];
        unsigned int arg;
    };
    struct AppBase *b = (struct AppBase *)&g_nu_tick_start;
    int r;

    b->tick = TMT_Retrieve_Clock();
    b->arg = arg;
    fatal_set_hook0((unsigned int)nu_nop_9684);
    fatal_set_mode(1u);
    r = TCC_Create_Task(b->tcb, "Main", boot_stage1_init, 0u, 0,
                    b->stack, 0x2000u, 20u, 5u, 10u, 12u);
    if (r != 0)
        fatal_error_handler(r);
}

/* 0x000113E8: handle driver-level ioctl commands (1, 2, 3, 110, 111, 120, 121). */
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

/* 0x00011B28: register and initialize a driver descriptor, logging OK/FAIL. */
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
    drv[0x58 / 4] = g_misc_id[2];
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
    console_puts_if_verbose(g_boot_100_msg);
    return rc;
}

