/* CFLAGS: -Os -fstack-protector */
/* Tuning Data driver (26) and its client wrappers. */

#include "tuning.h"
#include "drv.h"
#include "libc.h"
#include "nand_client.h"
#include "nand_parts.h"
#include "nand_scan.h"

#define TUNING_PART  8

struct Driver *g_tuning_handle = 0;

void tuning_reset_handle(void)
{
    g_tuning_handle = 0;
}

struct Driver *tuning_get_handle(void)
{
    if (!g_tuning_handle)
        g_tuning_handle = drv_open(26, -1);
    return g_tuning_handle;
}

int tuning_ioctl(struct DrvReq *req)
{
    struct Driver *drv = tuning_get_handle();

    if (!drv)
        return -6;
    drv_ioctl(drv, req);
    return req->status;
}

/* change one entry and save it. */
int tuning_cmd_set_entry(int idx, const void *entry)
{
    struct DrvReq req;

    if (!entry)
        return -15;
    req.cmd = 1002;
    req.timeout = 0;
    req.arg0 = idx;
    req.arg1 = (unsigned int)entry;
    return tuning_ioctl(&req);
}

/* read all TUNING_SIZE bytes. */
int tuning_cmd_read(void *data)
{
    struct DrvReq req;

    if (!data)
        return -15;
    req.cmd = 1001;
    req.timeout = 0;
    req.arg1 = (unsigned int)data;
    return tuning_ioctl(&req);
}

int tuning_cmd_save(void)
{
    struct DrvReq req;
    req.cmd = 1004;
    req.timeout = 0;
    return tuning_ioctl(&req);
}

/* read the values from NAND again. */
int tuning_cmd_load(void)
{
    struct DrvReq req;
    req.cmd = 1003;
    req.timeout = 0;
    return tuning_ioctl(&req);
}

void tuning_erase(unsigned char *data)
{
    memset(data, 0xFF, TUNING_SIZE);
}

void tuning_load(unsigned char *data)
{
    if (nand_read_units(nand_part_cmd_get_start(TUNING_PART), data, TUNING_SIZE) == 0)
        tuning_erase(data);
}

/* write the values to NAND. If that fails, go back to the ones in there. */
int tuning_save(unsigned char *data)
{
    unsigned int start = nand_part_cmd_get_start(TUNING_PART);

    if (nand_erase_good_blocks(start, nand_part_cmd_get_blocks(TUNING_PART)) != 0 &&
        nand_write_units(start, data, TUNING_SIZE) != TUNING_SIZE) {
        tuning_load(data);
        return -1;
    }
    return 0;
}

int tuning_set_entry(unsigned char *data, int idx, const void *entry)
{
    unsigned char *dst = data + idx * TUNING_ENTRY_SIZE;

    if (memcmp(dst, entry, TUNING_ENTRY_SIZE) == 0)
        return 0;
    memcpy(dst, entry, TUNING_ENTRY_SIZE);
    return tuning_save(data);
}

void tuning_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    unsigned char *data = ((struct Driver *)nu->info)->priv;

    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
    case 1003:
        tuning_load(data);
        break;
    case 7:
    case 100:
    case 101:
        break;
    case 1004:
        req->status = tuning_save(data);
        break;
    case 1001:
        memcpy((void *)req->arg1, data, TUNING_SIZE);
        break;
    case 1002:
        req->status = tuning_set_entry(data, req->arg0, (const void *)req->arg1);
        break;
    default:
        req->status = -6;
        break;
    }
}
