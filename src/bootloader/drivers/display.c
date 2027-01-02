/* CFLAGS: -Os -fstack-protector */
/* Display driver (31). */

#include "display.h"
#include "backlight.h"
#include "dma.h"
#include "drv.h"
#include "events.h"
#include "lcd.h"
#include "libc.h"
#include "pmu_client.h"
#include "vic.h"

#define LCD_IRQ             22
#define DMA_CHANNEL_SHOW     0
#define DMA_CHANNEL_CAPTURE  1

struct DisplayPriv *g_display = 0;     /* for the interrupt handlers */

void display_set_dma_busy(struct DisplayPriv *disp)
{
    disp->dma |= DISPLAY_DMA_SHOW;
}

void display_clear_dma_busy(struct DisplayPriv *disp)
{
    disp->dma &= ~DISPLAY_DMA_SHOW;
}

/* the picture is on the LCD. */
void display_shown(unsigned int flags, unsigned int arg)
{
    (void)flags;
    display_clear_dma_busy((struct DisplayPriv *)arg);
}

int display_init(struct Driver *drv)
{
    struct DisplayPriv *disp = drv->priv;
    struct LcdInfo info;
    int size, rc;

    rc = lcd_cmd_get_info(&info);
    if (rc != 0)
        goto fail;
    size = info.height * info.width * 2;
    disp->size = size;
    disp->buffer = pool_alloc_or_fallback(size);
    if (!disp->buffer)
        goto fail;
    memset(disp->buffer, 0, size);
    rc = SMC_Create_Semaphore(disp->capture_sem, "CAP_DMA", 0, 11);
    if (rc != 0)
        goto fail;
    pmu_cmd_set_804_bit8();
    return rc;
fail:
    if (disp->capture_sem[3])
        SMC_Delete_Semaphore(disp->capture_sem);
    return -101;
}

void display_power_down(struct DisplayPriv *disp)
{
    (void)disp;
    backlight_cmd_off();
    pmu_cmd_clear_804_bit8();
}

/* stop copying, or save what is on the LCD. */
void display_suspend(struct Driver *drv)
{
    struct DisplayPriv *disp = drv->priv;
    void *fb = lcd_cmd_get_framebuffer();

    display_power_down(disp);
    if (disp->buffered) {
        if (disp->timer.id)
            TMS_Control_Timer(&disp->timer, TIMER_DISABLE);
        vic_disable_irq(LCD_IRQ);
    } else {
        memcpy(disp->buffer, fb, disp->size);
    }
}

/* copy the picture to the LCD. */
void display_show(struct DisplayPriv *disp)
{
    void *fb = lcd_cmd_get_framebuffer();

    display_set_dma_busy(disp);
    dma_start(DMA_CHANNEL_SHOW, (unsigned int)disp->buffer, (unsigned int)fb, disp->size, display_shown, (unsigned int)disp);
}

void display_resume(struct Driver *drv)
{
    struct DisplayPriv *disp = drv->priv;
    void *fb = lcd_cmd_get_framebuffer();

    if (disp->buffered) {
        pmu_cmd_set_804_bit8();
        display_show(disp);
    } else {
        pmu_cmd_clear_804_bit8();
        memcpy(fb, disp->buffer, disp->size);
        pmu_cmd_set_804_bit8();
    }
}

void display_start_capture(struct DisplayPriv *disp)
{
    if (disp->capture_buffer) {
        disp->dma |= DISPLAY_DMA_CAPTURE;
        dma_start(DMA_CHANNEL_CAPTURE, (unsigned int)disp->buffer, (unsigned int)disp->capture_buffer, disp->size,
                  display_captured, (unsigned int)disp);
    } else {
        disp->dma &= ~DISPLAY_DMA_CAPTURE;
    }
}

void display_irq_init(struct DisplayPriv *disp)
{
    void (*old)();

    g_display = disp;
    if (TCC_Create_HISR(disp->hisr, "LCD_HISR", display_hisr, 1, disp->hisr_stack, sizeof(disp->hisr_stack)) != 0)
        return;
    if (TCC_Register_LISR(vic_get_irq_bit(LCD_IRQ), display_lisr, &old) != 0)
        return;
    vic_select_irq(LCD_IRQ);
    vic_enable_irq(LCD_IRQ);
}

/* copy the picture to the LCD every 10 ticks, in step with the LCD's frames. */
void display_start_buffering(struct DisplayPriv *disp)
{
    if (disp->buffered)
        return;
    TMS_Create_Timer(&disp->timer, "DISPCPY", display_timer, (unsigned int)disp, 10, 10, TIMER_ENABLE);
    disp->buffered = 1;
    display_irq_init(disp);
}

/* the LCD has finished a frame. */
void display_hisr(void)
{
    struct DisplayPriv *disp = g_display;

    if (LCD_REGS->int_status & LCD_INT_VCOMP) {
        LCD_REGS->int_enable &= ~LCD_INT_VCOMP;
        LCD_REGS->int_clear = LCD_INT_VCOMP;
        display_show(disp);
    } else {
        vic_enable_irq(LCD_IRQ);
    }
}

/* ask for an interrupt at the end of the frame. */
void display_wait_vcomp(void)
{
    LCD_REGS->ctrl |= LCD_CTRL_VCOMP;
    LCD_REGS->int_clear = LCD_INT_VCOMP;
    LCD_REGS->int_enable |= LCD_INT_VCOMP;
    vic_enable_irq(LCD_IRQ);
}

void display_timer(unsigned int arg)
{
    (void)arg;
    display_wait_vcomp();
}

void display_lisr(void)
{
    struct DisplayPriv *disp = g_display;

    vic_disable_irq(LCD_IRQ);
    TCT_Activate_HISR(disp->hisr);
}

void display_irq_deinit(struct DisplayPriv *disp)
{
    void (*old)();

    vic_disable_irq(LCD_IRQ);
    TCC_Delete_HISR(disp->hisr);
    TCC_Register_LISR(vic_get_irq_bit(LCD_IRQ), 0, &old);
}

void display_stop_buffering(struct DisplayPriv *disp)
{
    if (!disp->buffered)
        return;
    if (disp->timer.id) {
        TMS_Control_Timer(&disp->timer, TIMER_DISABLE);
        TMS_Delete_Timer(&disp->timer);
    }
    disp->buffered = 0;
    while (disp->dma)
        ;
    display_irq_deinit(disp);
}

void display_close(struct Driver *drv)
{
    struct DisplayPriv *disp = drv->priv;

    display_power_down(disp);
    if (disp->buffered)
        display_stop_buffering(disp);
    if (disp->buffer)
        dmc_free_if_in_pool(disp->buffer);
    if (disp->capture_sem[3])
        SMC_Delete_Semaphore(disp->capture_sem);
}

void display_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    struct DisplayPriv *disp;

    req->status = -15;
    drv = (struct Driver *)nu->info;
    disp = drv->priv;
    if (!disp)
        return;
    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
        if (!disp->initialized) {
            req->status = display_init(drv);
            if (req->status == 0)
                disp->initialized = 1;
        }
        break;
    case 101:
        display_resume(drv);
        break;
    case 7:
        display_close(drv);
        disp->initialized = 0;
        break;
    case 100:
        display_suspend(drv);
        break;
    case 103:
        req->arg0 = disp->dma ? 2 : 0;
        break;
    case 1001:
        lcd_cmd_on();
        backlight_cmd_on();
        if (disp->buffered && disp->timer.id)
            TMS_Control_Timer(&disp->timer, TIMER_ENABLE);
        break;
    case 1002:
        if (disp->buffered) {
            if (disp->timer.id)
                TMS_Control_Timer(&disp->timer, TIMER_DISABLE);
            vic_disable_irq(LCD_IRQ);
        }
        backlight_cmd_off();
        lcd_cmd_off();
        break;
    case 1003:
        if (req->arg0)
            display_start_buffering(disp);
        else
            display_stop_buffering(disp);
        break;
    case 1004:
        if (disp->buffered)
            req->arg1 = (unsigned int)disp->buffer;
        else
            req->arg1 = (unsigned int)lcd_cmd_get_framebuffer();
        break;
    case 1005:
        disp->capture_buffer = (void *)req->arg1;
        break;
    case 1006:
        display_start_capture(disp);
        SMC_Obtain_Semaphore(disp->capture_sem, 0xFFFFFFFFu);
        break;
    default:
        req->status = -6;
        break;
    }
}

/* the picture is in the capture buffer. */
void display_captured(unsigned int flags, unsigned int arg)
{
    struct DisplayPriv *disp = (struct DisplayPriv *)arg;

    (void)flags;
    disp->dma &= ~DISPLAY_DMA_CAPTURE;
    SMC_Release_Semaphore(disp->capture_sem);
}
