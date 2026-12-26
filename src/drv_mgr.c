/* CFLAGS: -Os */
/* Device manager: lookup/open, ioctl dispatch, close, and small helpers. */

#include "drv.h"
#include "nucleus/nucleus.h"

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
    return nu_invoke_cb_16aa0((unsigned int *)obj_get_name(drv), (unsigned int)req);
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
    nu_invoke_cb_16aa0((unsigned int *)obj_get_name(drv), (unsigned int)&req);
    nu_delete_driver_16bbc((unsigned int *)obj_get_name(drv));
    drv->nu_drv = 0;
    return 0;
}

extern void mmio_bic_locked(volatile unsigned int *reg, unsigned int mask);
extern void mmio_orr_locked(volatile unsigned int *reg, unsigned int mask);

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

extern int stub_zero_df6c(void);
extern int boot_get_version_u32(void);

/* 0x0000FDD0 */
int call_fd64_if_5(void)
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
    rtos_protect(obj);
    obj[2] = a2;
    obj[3] = a3;
    obj[4] = 0;
    obj[5] = 0;
    obj[6] = 0;
    rtos_unprotect();
    return 0;
}

/* 0x00007E7C: pop one byte from ring buffer under rtos_protect. */
int RingBuf_Pop(unsigned int *rb, unsigned char *out)
{
    int rc;

    rtos_protect(rb);
    if ((int)rb[6] > 0) {
        rc = 0;
        *out = ((const unsigned char *)rb[2])[rb[4]];
        rb[4] = (rb[4] + 1u) % rb[3];
        rb[6]--;
    } else {
        rc = -51;
    }
    rtos_unprotect();
    return rc;
}

/* 0x00007EDC: push one byte into ring buffer under rtos_protect. */
int RingBuf_Push(unsigned int *rb, unsigned char byte)
{
    int rc;

    rtos_protect(rb);
    if (rb[6] < rb[3]) {
        rc = 0;
        ((unsigned char *)rb[2])[rb[5]] = byte;
        rb[5] = (rb[5] + 1u) % rb[3];
        rb[6]++;
    } else {
        rc = -51;
    }
    rtos_unprotect();
    return rc;
}
