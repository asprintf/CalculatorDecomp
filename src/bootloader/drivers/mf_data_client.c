/* CFLAGS: -Os -fstack-protector */
/* Manufacturing data, as the boot loader reads it. */

#include "mf_data_client.h"
#include "mf_data.h"
#include "drv.h"

unsigned short mf_cmd_get_tag_5200(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.timeout = 0;
    if (mf_ioctl(&req) != 0)
        return 0;
    return req.arg0;
}
