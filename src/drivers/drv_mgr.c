/* CFLAGS: -Os -fno-inline -fno-strict-aliasing */
/* Driver manager: registration, open, close, commands and broadcasts. */

#include "drv.h"
#include "boot_info.h"
#include "console.h"
#include "dma.h"
#include "pool_table.h"
#include "libc.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "vic.h"

extern unsigned int g_init_tbl_start;
extern unsigned int g_init_tbl_end;

/* commands every driver has: 1 init, 2/3 enable and disable, 110/111 logging off and on, 120/121 PrimeCell
   and peripheral ID. The rest go to the driver. */
void Drv_Common_Ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;

    if (!req)
        return;
    if (!nu || !(drv = (struct Driver *)nu->info)) {
        req->status = -4;
        return;
    }
    req->status = -51;
    switch ((int)req->cmd) {
    case 1:
        if (drv->use_ext_nu)
            drv->ext_nu = nu;
        break;
    case 2:
        drv->disabled = 0u;
        req->status = 0;
        break;
    case 3:
        drv->disabled = 1u;
        req->status = 0;
        break;
    case 110:
        drv->verbose = 0u;
        req->status = 0;
        break;
    case 111:
        drv->verbose = 1u;
        req->status = 0;
        break;
    case 120:
        if (drv->base) {
            volatile const unsigned int *regs = (volatile const unsigned int *)drv->base;
            unsigned int b3 = regs[0xFFC / 4];
            unsigned int b2 = regs[0xFF8 / 4];
            unsigned int b1 = regs[0xFF4 / 4];
            unsigned int b0 = regs[0xFF0 / 4];
            req->arg0 = ((b3 << 24) | (b0 & 0xFFu)) | ((b2 & 0xFFu) << 16) | ((b1 & 0xFFu) << 8);
            req->status = 0;
        }
        break;
    case 121:
        if (drv->base) {
            volatile const unsigned int *regs = (volatile const unsigned int *)drv->base;
            unsigned int b3 = regs[0xFEC / 4];
            unsigned int b2 = regs[0xFE8 / 4];
            unsigned int b1 = regs[0xFE4 / 4];
            unsigned int b0 = regs[0xFE0 / 4];
            req->arg0 = ((b3 << 24) | (b0 & 0xFFu)) | ((b2 & 0xFFu) << 16) | ((b1 & 0xFFu) << 8);
            req->status = 0;
        }
        break;
    default:
        break;
    }
    if (req->cmd != 1u) {
        if (!drv->registered)
            return;
    } else {
        if (drv->registered)
            return;
    }
    if (drv->ioctl && req->status != 0)
        drv->ioctl(nu, req);
}

/* number of entries in the device table. */
int drv_table_count(void)
{
    return (int)(&g_init_tbl_end - &g_init_tbl_start);
}

/* first entry of the device table. */
struct Driver **drv_table_start(void) { return (struct Driver **)&g_init_tbl_start; }

struct Driver *drv_open(unsigned int id, unsigned int sub_id)
{
    struct Driver **tbl = drv_table_start();
    int count = drv_table_count();
    int i;

    for (i = 0; i < count; i++) {
        struct Driver *drv = tbl[i];
        if (id == drv->id &&
            (sub_id == 0xFFFFFFFFu || sub_id == (drv->sub_id & 0x7FFFFFFFu)) &&
            drv->disabled == 0 &&
            drv->present(drv) != 0)
            return tbl[i];
    }
    return 0;
}

struct Driver *drv_open_disabled(unsigned int id, unsigned int sub_id)
{
    struct Driver **tbl = drv_table_start();
    int count = drv_table_count();
    int i;

    for (i = 0; i < count; i++) {
        struct Driver *drv = tbl[i];
        if (id == drv->id &&
            sub_id == drv->sub_id &&
            drv->disabled != 0 &&
            drv->present(drv) != 0)
            return tbl[i];
    }
    return 0;
}

int drv_ioctl(struct Driver *drv, struct DrvReq *req)
{
    if (!drv)
        return -4;
    if (!req)
        return -15;
    if (!drv->registered)
        return -51;
    return IOC_Request_Driver((unsigned int *)drv_get_nu_driver(drv), (unsigned int)req);
}

int drv_get_periph_id(struct Driver *drv, unsigned int *out)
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

int drv_get_primecell_id(struct Driver *drv, unsigned int *out)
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

int drv_set_verbose(struct Driver *drv, int flag)
{
    struct DrvReq req;

    req.cmd = flag ? 0x6Fu : 0x6Eu;
    return drv_ioctl(drv, &req);
}

int drv_set_disabled(struct Driver *drv, int flag)
{
    struct DrvReq req;

    req.cmd = flag ? 3u : 2u;
    return drv_ioctl(drv, &req);
}

int drv_close(struct Driver *drv)
{
    struct DrvReq req;

    if (!drv)
        return -4;
    if (!drv->registered)
        return 0;
    req.cmd = 7u;
    IOC_Request_Driver((unsigned int *)drv_get_nu_driver(drv), (unsigned int)&req);
    IOC_Delete_Driver((unsigned int *)drv_get_nu_driver(drv));
    drv->registered = 0;
    return 0;
}

/* register and initialize a driver descriptor, logging OK/FAIL. */
int drv_register_and_init(struct Driver *drv, unsigned int pool0, unsigned int pool1)
{
    struct DrvReq req;
    int rc;

    if (!drv)
        return -4;
    if (!drv->name || !drv->ioctl)
        return -6;
    if (drv->registered)
        return 0;
    rc = IOC_Create_Driver((unsigned char *)&drv->nu, drv->name, (unsigned int)Drv_Common_Ioctl);
    if (rc != 0)
        return rc;
    drv->nu.info = drv;
    drv->pools[0] = pool0;
    drv->pools[1] = pool1;
    drv->verbose = g_verbose_log;
    drv->field_58 = g_misc_id.field_08;
    req.timeout = 0u;
    req.len = pool0;
    req.cmd = 1u;
    req.arg1 = pool1;
    IOC_Request_Driver((unsigned int *)&drv->nu, (unsigned int)&req);
    rc = req.status;
    if (rc == 0) {
        drv->registered = 1u;
        console_puts_if_verbose("  OK         ");
    } else {
        IOC_Delete_Driver((unsigned int *)&drv->nu);
        console_puts_if_verbose("  FAIL       ");
    }
    console_puts_if_verbose(drv->name);
    console_puts_if_verbose("\r\n");
    return rc;
}

/* ask every driver how busy it is (command 103) and return the highest answer; 2 rules out deep sleep. */
unsigned char Drv_Query_Max_Busy(void)
{
    struct NuDriver *ptrs[50];
    struct DrvReq req;
    unsigned int n = IOF_Established_Drivers();
    unsigned int max = 0;
    unsigned int i;

    if (n > 50u)
        n = 50u;
    n = IOF_Driver_Pointers((unsigned int *)ptrs, n);
    for (i = 0; i < n; i++) {
        struct NuDriver *nu = ptrs[i];
        struct Driver *drv = (struct Driver *)nu->info;
        if (drv->reports_busy) {
            req.arg0 = 0u;
            req.cmd = 103u;
            if (IOC_Request_Driver((unsigned int *)nu, (unsigned int)&req) == 0 && req.arg0 > max)
                max = req.arg0 & 0xFFu;
        }
    }
    return max;
}

/* send a request to every registered driver, in registration order or in reverse. */
void Drv_Broadcast_Request(const void *req_in, int reverse)
{
    struct NuDriver *ptrs[50];
    struct DrvReq req;
    unsigned int n = IOF_Established_Drivers();
    unsigned int i;
    int idx;

    if (n > 50u)
        n = 50u;
    n = IOF_Driver_Pointers((unsigned int *)ptrs, n);
    idx = reverse ? (int)(n - 1u) : 0;
    for (i = 0; i < n; i++) {
        memcpy(&req, req_in, sizeof(req));
        IOC_Request_Driver((unsigned int *)ptrs[idx], (unsigned int)&req);
        if (!reverse)
            idx++;
        else
            idx--;
    }
}

void drv_broadcast_ready(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x82u;
    req.arg0 = arg;
    Drv_Broadcast_Request(&req, 0);
}

void drv_broadcast_verbose(int flag)
{
    struct DrvReq req;
    req.cmd = flag ? 0x6Fu : 0x6Eu;
    Drv_Broadcast_Request(&req, 0);
}

/* close every open driver, then the DMA interrupt. */
void drv_close_all(void)
{
    struct Driver **tbl = drv_table_start();
    int count = drv_table_count();
    int i;

    for (i = 0; i < count; i++) {
        struct Driver *drv = tbl[i];
        if (drv->registered)
            drv->close(drv);
    }
    dma_hisr_delete();
}

/* probe and initialize all drivers in the registration table. */
void drv_init_all(void)
{
    struct Driver **tbl = drv_table_start();
    int count = drv_table_count();
    int i;

    vic_choose_irq_map();
    dma_hisr_init();
    for (i = 0; i < count; i++) {
        struct Driver *drv = tbl[i];
        if (!drv->disabled && drv->present(drv)) {
            unsigned int pool0 = pool_table_get(drv->pool_ids[0], 0u);
            unsigned int pool1 = pool_table_get(drv->pool_ids[1], 1u);
            drv->init(drv, pool0, pool1);
            drv_broadcast_ready(drv->id);
        }
    }
    if (g_verbose_log != 0u)
        boot_print_clocks();
    console_puts_if_verbose("Driver initialization complete.\r\n");
}
