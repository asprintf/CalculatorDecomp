/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the PMU driver (15). */

#include "pmu_client.h"
#include "drv.h"
#include "pmu.h"
#include "sys_stubs.h"

/* [0] read the clock registers directly, [1] the driver handle */
extern unsigned int volatile g_pmu_client[];

void *pmu_get_handle(void)
{
    if (!g_pmu_client[1])
        g_pmu_client[1] = (unsigned int)drv_open(15, -1);
    return (void *)g_pmu_client[1];
}

void pmu_cmd_set_830_834_field(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x40Eu;
    req.arg0 = a;
    req.arg1 = (unsigned int)&b;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_prepare_sleep(void)
{
    struct DrvReq req;
    req.cmd = 0x3F9u;
    drv_ioctl(pmu_get_handle(), &req);
}

unsigned int pmu_cmd_1016(void)
{
    struct DrvReq req;
    req.cmd = 0x3F8u;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

void pmu_cmd_1015(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F7u;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}

unsigned char pmu_cmd_get_rail(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F6u;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
    return (unsigned char)req.arg0;
}

void pmu_cmd_set_rail(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3F5u;
    req.arg0 = a;
    req.arg1 = b;
    drv_ioctl(pmu_get_handle(), &req);
}

unsigned int pmu_cmd_get_on_key_level(void)
{
    struct DrvReq req;
    req.cmd = 0x40Au;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

void pmu_cmd_clear_804_bit8(void)
{
    struct DrvReq req;
    req.cmd = 0x40Du;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_set_804_bit8(void)
{
    struct DrvReq req;
    req.cmd = 0x40Cu;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_set_800_mode(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x40Bu;
    req.arg0 = a;
    req.arg2 = b;
    drv_ioctl(pmu_get_handle(), &req);
}

unsigned int pmu_cmd_reset(void)
{
    struct DrvReq req;
    pmu_cmd_clear_804_bit8();
    req.cmd = 0x409u;
    return (unsigned int)drv_ioctl(pmu_get_handle(), &req);
}

unsigned int pmu_cmd_get_810_bit4(void)
{
    struct DrvReq req;
    req.cmd = 0x408u;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

unsigned int pmu_cmd_get_810_bit0(void)
{
    struct DrvReq req;
    req.cmd = 0x407u;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

int pmu_cmd_810_bit0_is_clear(void)
{
    return pmu_cmd_get_810_bit0() == 0;
}

void pmu_cmd_restore_clocks(void)
{
    struct DrvReq req;
    req.cmd = 0x404u;
    drv_ioctl(pmu_get_handle(), &req);
}

unsigned char pmu_cmd_enter_sleep(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x403u;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
    return (unsigned char)req.arg0;
}

unsigned int pmu_cmd_apply_pending_freq(void)
{
    struct DrvReq req;
    req.cmd = 0x402u;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

unsigned char pmu_cmd_1030(void)
{
    struct DrvReq req;
    req.cmd = 0x406u;
    drv_ioctl(pmu_get_handle(), &req);
    return (unsigned char)req.arg0;
}

unsigned int pmu_cmd_1029(void)
{
    struct DrvReq req;
    req.cmd = 0x405u;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

void pmu_cmd_set_mode(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x401u;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}

unsigned char pmu_cmd_get_freq_step(void)
{
    struct DrvReq req;
    req.cmd = 0x400u;
    drv_ioctl(pmu_get_handle(), &req);
    return (unsigned char)req.arg0;
}

void pmu_cmd_set_818_bit4(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3FFu;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}

unsigned int pmu_cmd_get_clock_reg(void)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

unsigned int pmu_cmd_get_pll_clock(void)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

unsigned int pmu_cmd_get_apb_clock(void)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

unsigned int clock_get_apb(void)
{
    if (g_pmu_client[0])
        return clock_read_apb();
    return pmu_cmd_get_apb_clock();
}

unsigned int pmu_cmd_get_ahb_clock(void)
{
    struct DrvReq req;
    req.cmd = 0x3FBu;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

unsigned int clock_get_ahb(void)
{
    if (g_pmu_client[0])
        return clock_read_ahb();
    return pmu_cmd_get_ahb_clock();
}

unsigned int pmu_cmd_get_cpu_clock(void)
{
    struct DrvReq req;
    req.cmd = 0x3FAu;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

unsigned int clock_get_cpu(void)
{
    if (g_pmu_client[0])
        return clock_read_cpu();
    return pmu_cmd_get_cpu_clock();
}

void pmu_cmd_1009(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F1u;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}

/* return what woke the calculator up. The name is from the ROM's own log message. */
unsigned char TI_PMU_wakeupStatus(void)
{
    struct DrvReq req;
    unsigned int name;

    req.cmd = 0x3EFu;
    drv_ioctl(pmu_get_handle(), &req);
    name = pmu_wakeup_source_name((unsigned char)req.arg0);
    log_stub("../device/pmu/src/pmu.c", 171u, 0x0A000001u, 2u,
             "%s(): Woke up with %s.\r\n", "TI_PMU_wakeupStatus", name);
    return (unsigned char)req.arg0;
}

void pmu_cmd_wakeup_ack_all(void)
{
    struct DrvReq req;
    req.cmd = 0x3F2u;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_wakeup_ack(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F0u;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_wakeup_disable(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_wakeup_enable(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_rails_off(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    drv_ioctl(pmu_get_handle(), &req);
}

unsigned int pmu_cmd_periph_is_off(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
    return req.arg0;
}

void pmu_cmd_1012(void)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_1011(void)
{
    struct DrvReq req;
    req.cmd = 0x3F3u;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_periph_on(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_periph_off(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = val;
    drv_ioctl(pmu_get_handle(), &req);
}
