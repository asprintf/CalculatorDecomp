/* CFLAGS: -Os -fstack-protector */
/* LCD controller driver (29). */

#include "lcd.h"
#include "boot_info.h"
#include "drv.h"
#include "libc.h"
#include "model.h"

/* clear the picture, set the timing for the size of the panel and switch it on. */
void lcd_init(struct Driver *drv)
{
    struct LcdPriv *lcd = drv->priv;
    unsigned int width = lcd->width, height = lcd->height;

    memset(lcd->framebuffer, 0, height * width * 2);
    LCD_REGS->timing0 = 0x14250000 + 0x900 + (((width >> 4) - 1) << 2);
    LCD_REGS->timing1 = (width - 1) + 0x03780C00;
    LCD_REGS->timing2 = ((height - 1) << 16) + 0x3802;
    LCD_REGS->timing3 = 0;
    LCD_REGS->upper_base = (unsigned int)lcd->framebuffer;
    LCD_REGS->lower_base = (unsigned int)lcd->framebuffer;
    LCD_REGS->ctrl |= LCD_CTRL_VCOMP;
    lcd_panel_detect(drv);
    lcd_panel_on(0x12C);
}

void lcd_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    struct LcdPriv *lcd;

    req->status = -15;
    drv = (struct Driver *)nu->info;
    lcd = drv->priv;
    if (!lcd)
        return;
    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
    case 101:
    case 1001:
        if (BOOT_INFO->display_flags & BOOT_LCD_ON) {
            lcd_panel_detect(drv);
            lcd->on = 1;
        } else {
            lcd_init(drv);
            lcd->on = 1;
            BOOT_INFO->display_flags |= BOOT_LCD_ON;
        }
        break;
    case 7:
    case 100:
    case 1007:
        if (lcd->on || (BOOT_INFO->display_flags & BOOT_LCD_ON)) {
            lcd_panel_off();
            lcd->on = 0;
            BOOT_INFO->display_flags &= ~BOOT_LCD_ON;
        }
        break;
    case 1002:
        req->arg0 = lcd->on;
        break;
    case 1003:
        req->arg0 = lcd->height;
        break;
    case 1004:
        req->arg0 = lcd->width;
        break;
    case 1005:
        req->arg0 = (unsigned int)lcd->framebuffer;
        break;
    case 1006: {
        struct LcdInfo *info = req->buf;

        info->height = lcd->height;
        info->width = lcd->width;
        info->bpp = lcd->bpp;
        break;
    }
    case 1008:
        req->arg0 = lcd->panel;
        break;
    default:
        req->status = -6;
        break;
    }
}
