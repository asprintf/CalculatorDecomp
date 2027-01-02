/* CFLAGS: -Os -fstack-protector */
/* Backlight driver (27): a PWM output of the LCD timer. */

#include "backlight.h"
#include "boot_info.h"
#include "debug_log.h"
#include "drv.h"
#include "mf_data.h"
#include "model.h"
#include "pmu_client.h"
#include "timer.h"

/* Registers of the PWM block. The first and the third group are set up once and not explained by the code. */
struct PwmRegs {
    unsigned int reg_00;
    unsigned int reg_04;
    unsigned int reg_08;
    unsigned int pad_0c[2];
    unsigned int level;             /* +0x14 */
    unsigned int period;            /* +0x18 */
    unsigned int pad_1c;
    unsigned int enable;            /* +0x20 */
    unsigned int reg_24;
    unsigned int reg_28;
    unsigned int reg_2c;
};

#define PWM ((volatile struct PwmRegs *)0x90130000u)

#define BACKLIGHT_PERIPH         20
#define BACKLIGHT_PERIOD         255
#define BACKLIGHT_DEFAULT_LEVEL  149
#define PWM_MAX                  0xFFFFFu

int backlight_level_is_valid(const struct BacklightPriv *bl, unsigned int level)
{
    if (level > bl->darkest)
        return 0;
    return level >= bl->brightest;
}

void backlight_set_range(struct BacklightPriv *bl, const struct BacklightRange *range)
{
    unsigned int level = range->level, darkest = range->darkest, step = range->step;

    bl->darkest = darkest;
    bl->level = level;
    bl->step = step;
    bl->brightest = range->brightest;
}

void backlight_set_pwm(unsigned int level, unsigned int period, unsigned int enable)
{
    PWM->enable = 0;
    PWM->level = level;
    PWM->period = period;
    if (enable)
        PWM->enable = 1;
}

void backlight_init_pwm(unsigned int enable)
{
    PWM->enable = 0;
    if (!enable)
        return;
    PWM->reg_00 = 45000;
    PWM->reg_04 = 30000;
    PWM->reg_08 = 20000;
    PWM->reg_24 = 0x281C20;
    PWM->reg_28 = 16;
    PWM->reg_2c = 90;
    PWM->enable = 1;
}

void backlight_shutdown(struct BacklightPriv *bl)
{
    backlight_set_pwm(PWM_MAX, PWM_MAX, bl->enabled);
    pmu_cmd_periph_off(BACKLIGHT_PERIPH);
    pmu_cmd_set_800_mode(0, 0);
    PWM->enable = 0;
    bl->off = 1;
    BOOT_INFO->display_flags &= ~BOOT_BACKLIGHT_ON;
}

void backlight_init(struct Driver *drv, int read_range)
{
    struct BacklightRange range;
    struct BacklightPriv *bl = drv->priv;

    if (read_range) {
        if (!bl->enabled)
            drv->name = "backlight{AutoDim Disabled}";
        if (mf_cmd_get_backlight_range(&range) == 0)
            backlight_set_range(bl, &range);
    }
    bl->off = 0;
}

/* fade to half a step below the darkest level. */
unsigned int backlight_dim(struct BacklightPriv *bl)
{
    unsigned int target = (double)bl->darkest + (double)bl->step * 0.5;
    unsigned int level;

    for (level = bl->level; level < target; level += 6) {
        backlight_set_pwm(level, BACKLIGHT_PERIOD, bl->enabled);
        delay_ms_thunk(10);
    }
    backlight_set_pwm(target, BACKLIGHT_PERIOD, bl->enabled);
    return bl->level;
}

void backlight_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    struct BacklightPriv *bl;
    unsigned int level;

    req->status = -15;
    drv = (struct Driver *)nu->info;
    bl = drv->priv;
    if (!bl)
        return;
    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
        backlight_init(drv, 1);
        backlight_init_pwm(bl->enabled);
        break;
    case 7:
    case 100:
        backlight_shutdown(bl);
        break;
    case 101:
        backlight_init(drv, 0);
        backlight_init_pwm(bl->enabled);
        break;
    case 1001:
        backlight_set_pwm(PWM_MAX, PWM_MAX, bl->enabled);
        pmu_cmd_periph_off(BACKLIGHT_PERIPH);
        pmu_cmd_set_800_mode(0, 0);
        bl->off = 1;
        BOOT_INFO->display_flags &= ~BOOT_BACKLIGHT_ON;
        break;
    case 1002:
        pmu_cmd_set_800_mode(0, 1);
        pmu_cmd_periph_on(BACKLIGHT_PERIPH);
        backlight_set_pwm(bl->level, BACKLIGHT_PERIOD, bl->enabled);
        bl->off = 0;
        BOOT_INFO->display_flags |= BOOT_BACKLIGHT_ON;
        break;
    case 1003:
        if (bl->off == 0) {
            bl->level = BACKLIGHT_DEFAULT_LEVEL;
            backlight_set_pwm(bl->level, BACKLIGHT_PERIOD, bl->enabled);
        } else {
            req->status = -110;
        }
        break;
    case 1005:
        level = req->arg0;
        if (bl->off == 0 && backlight_level_is_valid(bl, level)) {
            bl->level = level;
            backlight_set_pwm(level, BACKLIGHT_PERIOD, bl->enabled);
        } else {
            req->status = -110;
        }
        break;
    case 1006:
        if (bl->off == 0) {
            level = bl->level - bl->step;
            if (backlight_level_is_valid(bl, level)) {
                bl->level = level;
                backlight_set_pwm(level, BACKLIGHT_PERIOD, bl->enabled);
            }
        }
        debug_log("../device/display/backlight/src/backlight_aladdin.c", 286, 0x0A000001, 2,
                  "%s():Backlight Incremented to 0x%04X(%d)\r\n", "bckltDriverEntry", bl->level, 10 - bl->level / bl->step);
        req->arg0 = bl->level;
        break;
    case 1007:
        if (bl->off == 0) {
            level = bl->level + bl->step;
            if (backlight_level_is_valid(bl, level)) {
                bl->level = level;
                backlight_set_pwm(level, BACKLIGHT_PERIOD, bl->enabled);
            }
        }
        debug_log("../device/display/backlight/src/backlight_aladdin.c", 299, 0x0A000001, 2,
                  "%s():Backlight Decremented to 0x%04X(%d)\r\n", "bckltDriverEntry", bl->level, 10 - bl->level / bl->step);
        req->arg0 = bl->level;
        break;
    case 1004:
        req->arg0 = bl->level;
        break;
    case 1008:
        req->arg0 = backlight_dim(bl);
        break;
    default:
        req->status = -6;
        break;
    }
}
