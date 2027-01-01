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
int nand_ctx_init(struct NandPriv *nand)
{
    int r = SMC_Create_Semaphore(nand->sema, "NAND", 0, 11);

    nand->waiters = 0;
    spi_nand_unlock_blocks();
    return r;
}

void nand_ctx_deinit(struct NandPriv *nand) { SMC_Delete_Semaphore(nand->sema); }

/* wait until the NAND driver is free, then take it. */
void nand_drv_lock(struct Driver *drv)
{
    struct NandPriv *nand = (struct NandPriv *)drv->priv;
    unsigned int wait;

    TCT_Protect(drv->lock);
    if (nand->busy != 0u)
        nand->waiters++;
    wait = nand->waiters;
    nand->busy = 1u;
    TCT_Unprotect();
    if (wait != 0u)
        SMC_Obtain_Semaphore(nand->sema, -1);
}

/* release the NAND driver and wake the next waiting task. */
void nand_drv_unlock(struct Driver *drv)
{
    struct NandPriv *nand = (struct NandPriv *)drv->priv;
    int notify = 0;

    TCT_Protect(drv->lock);
    if (nand->waiters != 0) {
        nand->waiters--;
        notify = 1;
    } else {
        nand->busy = 0;
    }
    TCT_Unprotect();
    if (notify)
        SMC_Release_Semaphore(nand->sema);
}

/* NAND driver ioctl dispatcher (cmds 1, 7, 100..103, 130, 1000..1014). */
void nand_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    struct NandPriv *nand;
    struct NandPageReq *page;
    struct NandBlockReq *block;

    req->status = 0;
    drv = (struct Driver *)nu->info;
    nand = (struct NandPriv *)drv->priv;
    switch ((int)req->cmd) {
    case 1u:
        nand_ctx_init(nand);
        break;
    case 7u:
        nand_ctx_deinit(nand);
        break;
    case 100u:
        gpio_set_output(0x1Du, 1);
        break;
    case 130u:
        if (req->arg0 == 23u)
            nand->quad = mf_cmd_get_nand_quad();
        break;
    case 101u:
        break;
    case 103u:
        req->arg0 = (nand->busy != 0u) ? 2u : 0u;
        break;
    case 1000u:
        memcpy((void *)req->arg1, nand_geom_get(), 44u);
        break;
    case 1001u:
        page = (struct NandPageReq *)req->arg1;
        nand_drv_lock(drv);
        if (nand_read_pages_spare_retry(page->tag, page->addr, page->data, page->user, page->user_len, &page->count, nand->quad) == 0)
            req->status = -1;
        nand_drv_unlock(drv);
        break;
    case 1002u:
        page = (struct NandPageReq *)req->arg1;
        nand_drv_lock(drv);
        req->status = nand_write_pages_spare(page->tag, page->addr, page->data, page->user, page->user_len, &page->count, nand->quad);
        nand_drv_unlock(drv);
        break;
    case 1005u:
        block = (struct NandBlockReq *)req->arg1;
        nand_drv_lock(drv);
        if (nand_erase_block(block->tag, block->addr, nand->quad) == 0)
            req->status = -1;
        nand_drv_unlock(drv);
        break;
    case 1007u:
        block = (struct NandBlockReq *)req->arg1;
        nand_drv_lock(drv);
        req->arg0 = nand_is_bad_block(block->tag, block->addr, nand->quad);
        nand_drv_unlock(drv);
        break;
    case 1011u:
        block = (struct NandBlockReq *)req->arg1;
        nand_drv_lock(drv);
        req->status = nand_get_oob_wear_state(block->tag, block->addr, &block->value, nand->quad);
        nand_drv_unlock(drv);
        break;
    case 1003u:
    case 1009u:
        nand_drv_lock(drv);
        req->status = nand_read_spare_pages((struct NandSpareReq *)req->arg1, nand->quad);
        nand_drv_unlock(drv);
        break;
    case 1004u:
    case 1010u:
        nand_drv_lock(drv);
        req->status = nand_write_spare_pages((struct NandSpareReq *)req->arg1, nand->quad);
        nand_drv_unlock(drv);
        break;
    case 1006u:
        block = (struct NandBlockReq *)req->arg1;
        nand_drv_lock(drv);
        if (nand_erase_blocks(block->tag, block->addr, block->value, nand->quad) == 0)
            req->status = -1;
        nand_drv_unlock(drv);
        break;
    case 1008u:
        page = (struct NandPageReq *)req->arg1;
        nand_drv_lock(drv);
        req->status = nand_read_pages_retry(page->addr, page->data, page->spare, &page->count, nand->quad);
        nand_drv_unlock(drv);
        break;
    case 1012u:
        if (req->arg0 == 2u) nand->quad = 1u; else nand->quad = 0u;
        break;
    case 1013u:
        req->arg0 = (nand->quad != 0u) ? 2u : 1u;
        break;
    case 1014u:
        nand_drv_lock(drv);
        req->arg0 = nand_print_bad_blocks(nand->quad);
        nand_drv_unlock(drv);
        break;
    default:
        req->status = -6;
        break;
    }
}

/* look for the flash chip once (CX II only). GPIO 29 is driven low before the probe. */
int cx2_nand_hw_probe(struct Driver *drv)
{
    struct NandPriv *nand = (struct NandPriv *)drv->priv;

    if (is_aladdin() && nand->probed == 0u) {
        gpio_set_direction(29u, 0u);
        gpio_set_output(29u, 0u);
        delay_ms_thunk(2u);
        if (nand_probe_otp_geom() == 0)
            nand->present = 1u;
        nand->probed = 1u;
    }
    return nand->present;
}
