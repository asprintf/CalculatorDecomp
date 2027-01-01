/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Serial NAND Flash driver (8): setup and commands. */

#include "nand.h"
#include "drv.h"
#include "gpio.h"
#include "libc.h"
#include "mf_data.h"
#include "model.h"
#include "nand_geom.h"
#include "nucleus/nucleus.h"
#include "spi_nand.h"
#include "timer.h"

/* create the NAND semaphore, reset the wait count and unlock the chip's blocks. */
int nand_ctx_init(unsigned char *obj)
{
    int r = SMC_Create_Semaphore(obj + 0x10, "NAND", 0, 11);
    *(unsigned int *)(obj + 0x38) = 0;
    spi_nand_unlock_blocks();
    return r;
}

void nand_ctx_deinit(unsigned char *p) { SMC_Delete_Semaphore(p + 16); }

/* wait until the NAND driver is free, then take it. */
void nand_drv_lock(unsigned char *drv)
{
    unsigned int *ctx = *(unsigned int **)(drv + 76);
    unsigned int wait;

    TCT_Protect(drv + 28);
    if (ctx[3] != 0u)
        ctx[56 / 4]++;
    wait = ctx[56 / 4];
    ctx[3] = 1u;
    TCT_Unprotect();
    if (wait != 0u)
        SMC_Obtain_Semaphore(ctx + 4, -1);
}

/* release the NAND driver and wake the next waiting task. */
void nand_drv_unlock(unsigned char *drv)
{
    unsigned char *ctx = *(unsigned char **)(drv + 0x4C);
    int notify = 0;

    TCT_Protect(drv + 0x1C);
    if (*(unsigned int *)(ctx + 0x38) != 0) {
        (*(unsigned int *)(ctx + 0x38))--;
        notify = 1;
    } else {
        *(unsigned int *)(ctx + 0x0C) = 0;
    }
    TCT_Unprotect();
    if (notify)
        SMC_Release_Semaphore(ctx + 0x10);
}

/* NAND driver ioctl dispatcher (cmds 1, 7, 100..103, 130, 1000..1014). */
void nand_drv_ioctl(unsigned int *drv, unsigned int *req_raw)
{
    struct DrvReq *req = (struct DrvReq *)req_raw;
    unsigned int wrap;
    unsigned int *ctx;
    unsigned int *p;

    req->status = 0;
    wrap = drv[7];
    ctx = *(unsigned int **)(wrap + 76);
    switch ((int)req->cmd) {
    case 1u:
        nand_ctx_init(ctx);
        break;
    case 7u:
        nand_ctx_deinit(ctx);
        break;
    case 100u:
        gpio_set_output(0x1Du, 1);
        break;
    case 130u:
        if (req->arg0 == 23u)
            ctx[2] = mf_cmd_get_nand_quad();
        break;
    case 101u:
        break;
    case 103u:
        req->arg0 = (ctx[3] != 0u) ? 2u : 0u;
        break;
    case 1000u:
        memcpy((void *)req->arg1, nand_geom_get(), 44u);
        break;
    case 1001u:
        p = (unsigned int *)req->arg1;
        nand_drv_lock((unsigned char *)wrap);
        if (nand_read_pages_spare_retry(p[0], p[4], (unsigned char *)p[1], (unsigned char *)p[2], p[5], (unsigned short *)(p + 6), ctx[2]) == 0)
            req->status = (unsigned int)-1;
        nand_drv_unlock(wrap);
        break;
    case 1002u:
        p = (unsigned int *)req->arg1;
        nand_drv_lock((unsigned char *)wrap);
        req->status = (unsigned int)nand_write_pages_spare(p[0], p[4], (const unsigned char *)p[1], (const unsigned char *)p[2], p[5], (unsigned short *)(p + 6), ctx[2]);
        nand_drv_unlock(wrap);
        break;
    case 1005u:
        p = (unsigned int *)req->arg1;
        nand_drv_lock((unsigned char *)wrap);
        if (nand_erase_block(p[0], p[1], ctx[2]) == 0)
            req->status = (unsigned int)-1;
        nand_drv_unlock(wrap);
        break;
    case 1007u:
        p = (unsigned int *)req->arg1;
        nand_drv_lock((unsigned char *)wrap);
        req->arg0 = (unsigned int)nand_is_bad_block(p[0], p[1], ctx[2]);
        nand_drv_unlock(wrap);
        break;
    case 1011u:
        p = (unsigned int *)req->arg1;
        nand_drv_lock((unsigned char *)wrap);
        req->status = (unsigned int)nand_get_oob_wear_state(p[0], p[1], p + 2, ctx[2]);
        nand_drv_unlock(wrap);
        break;
    case 1003u:
    case 1009u:
        nand_drv_lock((unsigned char *)wrap);
        req->status = (unsigned int)nand_read_spare_pages(req->arg1, ctx[2]);
        nand_drv_unlock(wrap);
        break;
    case 1004u:
    case 1010u:
        nand_drv_lock((unsigned char *)wrap);
        req->status = (unsigned int)nand_write_spare_pages((unsigned char *)req->arg1, ctx[2]);
        nand_drv_unlock(wrap);
        break;
    case 1006u:
        p = (unsigned int *)req->arg1;
        nand_drv_lock((unsigned char *)wrap);
        if (nand_erase_blocks(p[0], p[1], p[2], ctx[2]) == 0)
            req->status = (unsigned int)-1;
        nand_drv_unlock(wrap);
        break;
    case 1008u:
        p = (unsigned int *)req->arg1;
        nand_drv_lock((unsigned char *)wrap);
        req->status = (unsigned int)nand_read_pages_retry(p[4], (unsigned char *)p[1], (unsigned char *)p[3], (unsigned short *)(p + 6), ctx[2]);
        nand_drv_unlock(wrap);
        break;
    case 1012u:
        if (req->arg0 == 2u) ctx[2] = 1u; else ctx[2] = 0u;
        break;
    case 1013u:
        req->arg0 = (ctx[2] != 0u) ? 2u : 1u;
        break;
    case 1014u:
        nand_drv_lock((unsigned char *)wrap);
        req->arg0 = (unsigned int)nand_print_bad_blocks(ctx[2]);
        nand_drv_unlock(wrap);
        break;
    default:
        req->status = (unsigned int)-6;
        break;
    }
}

/* look for the flash chip once (CX II only). GPIO 29 is driven low before the probe. */
unsigned int cx2_nand_hw_probe(unsigned char *drv)
{
    unsigned int *ctx = *(unsigned int **)(drv + 76);

    if (is_model_cx2() && ctx[0] == 0u) {
        gpio_set_direction(29u, 0u);
        gpio_set_output(29u, 0u);
        delay_ms_thunk(2u);
        if (nand_probe_otp_geom() == 0)
        ctx[1] = 1u;
    ctx[0] = 1u;
    }
    return ctx[1];
}
