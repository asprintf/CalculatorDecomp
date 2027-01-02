/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the ADC driver (4). */

#include "adc_client.h"
#include "drv.h"
#include "sys_stubs.h"
#include "update.h"

struct Driver *g_adc_handle = 0;

struct Driver *adc_get_handle(void)
{
    if (!g_adc_handle)
        g_adc_handle = drv_open(4, -1);
    return g_adc_handle;
}

int adc_cmd_set_period(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3F0u;
    req.arg0 = arg;
    drv_ioctl(adc_get_handle(), &req);
    return req.status;
}

int adc_cmd_use_low_reference(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3EFu;
    req.arg0 = arg;
    drv_ioctl(adc_get_handle(), &req);
    return req.status;
}

/* a random number, made from ADC noise here. */
unsigned int boot_seed_rand_chip_id(void)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    drv_ioctl(adc_get_handle(), &req);
    return req.arg0;
}

void adc_cmd_1005(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    drv_ioctl(adc_get_handle(), &req);
}

void adc_cmd_1004(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    drv_ioctl(adc_get_handle(), &req);
}

int adc_cmd_1003(unsigned int arg)
{
    unsigned int result[5];      /* the driver ignores it */
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.arg0 = arg;
    req.arg1 = (unsigned int)result;
    drv_ioctl(adc_get_handle(), &req);
    return req.status;
}

/* measure a channel, in mV. */
int adc_read(int channel)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    req.arg0 = channel;
    drv_ioctl(adc_get_handle(), &req);
    return req.arg0;
}

unsigned int adc_cmd_read_raw(unsigned int channel)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = channel;
    drv_ioctl(adc_get_handle(), &req);
    return req.arg0;
}
