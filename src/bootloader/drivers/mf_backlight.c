/* CFLAGS: -Os -fstack-protector */
/* Client wrapper of the mf-data driver (23) for the backlight. */

#include "backlight.h"
#include "drv.h"
#include "mf_data.h"

/* read the brightness limits of this calculator. */
int mf_cmd_get_backlight_range(struct BacklightRange *out)
{
    struct DrvReq req;

    if (!out)
        return -15;
    req.cmd = 1018;
    req.timeout = 0;
    req.arg1 = (unsigned int)out;
    return mf_ioctl(&req);
}
