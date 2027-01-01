/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the PMU driver (15). */

#include "pmu_client.h"
#include "drv.h"
#include "pmu.h"
#include "sys_stubs.h"

extern unsigned int volatile g_var_a70c[];

void *drv_get_handle_15(void)
{
    if (!g_var_a70c[1])
        g_var_a70c[1] = (unsigned int)drv_open(15, -1);
    return (void *)g_var_a70c[1];
}

void drv15_cmd_40e(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x40Eu;
    req.arg0 = a;
    req.arg1 = (unsigned int)&b;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_cmd_3f9(void)
{
    struct DrvReq req;
    req.cmd = 0x3F9u;
    drv_ioctl(drv_get_handle_15(), &req);
}

unsigned int drv15_get_u32_3f8(void)
{
    struct DrvReq req;
    req.cmd = 0x3F8u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

void drv15_set_u32_3f7(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F7u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

unsigned char drv15_xfer_u8_3f6(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F6u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

void drv15_set_pair_3f5(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3F5u;
    req.arg0 = a;
    req.arg1 = b;
    drv_ioctl(drv_get_handle_15(), &req);
}

unsigned int drv15_get_u32_40a(void)
{
    struct DrvReq req;
    req.cmd = 0x40Au;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

void drv15_cmd_40d(void)
{
    struct DrvReq req;
    req.cmd = 0x40Du;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_cmd_40c(void)
{
    struct DrvReq req;
    req.cmd = 0x40Cu;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_set_40b(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x40Bu;
    req.arg0 = a;
    req.arg2 = b;
    drv_ioctl(drv_get_handle_15(), &req);
}

unsigned int drv15_cmd_40d_409(void)
{
    struct DrvReq req;
    drv15_cmd_40d();
    req.cmd = 0x409u;
    return (unsigned int)drv_ioctl(drv_get_handle_15(), &req);
}

unsigned int drv15_get_u32_408(void)
{
    struct DrvReq req;
    req.cmd = 0x408u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

unsigned int drv15_get_u32_407(void)
{
    struct DrvReq req;
    req.cmd = 0x407u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

int drv15_is_zero_407(void)
{
    return drv15_get_u32_407() == 0;
}

void drv15_cmd_404(void)
{
    struct DrvReq req;
    req.cmd = 0x404u;
    drv_ioctl(drv_get_handle_15(), &req);
}

unsigned char drv15_xfer_u8_403(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x403u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

unsigned int drv15_get_u32_402(void)
{
    struct DrvReq req;
    req.cmd = 0x402u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

unsigned char drv15_get_u8_406(void)
{
    struct DrvReq req;
    req.cmd = 0x406u;
    drv_ioctl(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

unsigned int drv15_get_u32_405(void)
{
    struct DrvReq req;
    req.cmd = 0x405u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

void drv15_set_u32_401(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x401u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

unsigned char drv15_get_u8_400(void)
{
    struct DrvReq req;
    req.cmd = 0x400u;
    drv_ioctl(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

void drv15_set_u32_3ff(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3FFu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

unsigned int drv15_get_u32_3fe(void)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

unsigned int drv15_get_u32_3fd(void)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

unsigned int drv15_get_u32_3fc(void)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

unsigned int drv15_get_3fc_dispatch(void)
{
    if (g_var_a70c[0])
        return clk_get_3();
    return drv15_get_u32_3fc();
}

unsigned int drv15_get_u32_3fb(void)
{
    struct DrvReq req;
    req.cmd = 0x3FBu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

unsigned int drv15_get_3fb_dispatch(void)
{
    if (g_var_a70c[0])
        return clk_get_2();
    return drv15_get_u32_3fb();
}

unsigned int drv15_get_u32_3fa(void)
{
    struct DrvReq req;
    req.cmd = 0x3FAu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

unsigned int drv15_get_3fa_dispatch(void)
{
    if (g_var_a70c[0])
        return clk_get_1();
    return drv15_get_u32_3fa();
}

void drv15_set_u32_3f1(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F1u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* TI_PMU_wakeupStatus — query drv15 cmd 0x3EF and return wakeup byte. */
unsigned char TI_PMU_wakeupStatus(void)
{
    unsigned int req[10];
    unsigned int name;

    req[0] = 0x3EFu;
    drv_ioctl((struct DrvObj *)drv_get_handle_15(), (struct DrvReq *)req);
    name = pmu_get_table(((unsigned char *)req)[12]);
    nop_ded8("../device/pmu/src/pmu.c", 171u, 0x0A000001u, 2u,
             "%s(): Woke up with %s.\r\n", "TI_PMU_wakeupStatus", name);
    return ((unsigned char *)req)[12];
}

void drv15_cmd_3f2(void)
{
    struct DrvReq req;
    req.cmd = 0x3F2u;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_set_u32_3f0(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F0u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_set_u32_3ee(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_set_u32_3ed(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_cmd_3ec(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    drv_ioctl(drv_get_handle_15(), &req);
}

unsigned int drv15_xfer_u32_3eb(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

void drv15_cmd_3f4(void)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_cmd_3f3(void)
{
    struct DrvReq req;
    req.cmd = 0x3F3u;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_set_u32_3ea(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

void drv15_set_u32_3e9(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}
