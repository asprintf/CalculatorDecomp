/* CFLAGS: -Os -fstack-protector */
/* Model of this calculator. */

#include "device_id.h"
#include "device_tag.h"
#include "mf_data_client.h"

unsigned short device_get_tag_5200(void)
{
    return mf_cmd_get_tag_5200();
}

int device_tag_is_1(void)
{
    return device_get_tag_5200() == 1;
}
