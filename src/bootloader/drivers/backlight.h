#ifndef BACKLIGHT_H
#define BACKLIGHT_H

/* Backlight driver (27). Levels are PWM values: 0 is the brightest. */

struct DrvReq;
struct NuDriver;
struct Driver;

/* Brightness limits from the manufacturing data. */
struct BacklightRange {
    unsigned int darkest;
    unsigned int brightest;
    unsigned int level;
    unsigned int step;
};

struct BacklightPriv {
    unsigned int off;               /* +0x00: 1 while switched off */
    unsigned int enabled;           /* +0x04: 0 = the PWM stays off */
    unsigned int darkest;           /* +0x08 */
    unsigned int brightest;         /* +0x0C */
    unsigned int level;             /* +0x10 */
    unsigned int step;              /* +0x14 */
};

/* driver */
int backlight_level_is_valid(const struct BacklightPriv *bl, unsigned int level);
void backlight_set_range(struct BacklightPriv *bl, const struct BacklightRange *range);
void backlight_set_pwm(unsigned int level, unsigned int period, unsigned int enable);
void backlight_init_pwm(unsigned int enable);
void backlight_shutdown(struct BacklightPriv *bl);
void backlight_init(struct Driver *drv, int read_range);
unsigned int backlight_dim(struct BacklightPriv *bl);
void backlight_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);

/* client */
int mf_cmd_get_backlight_range(struct BacklightRange *out);
struct Driver *backlight_get_handle(void);
int backlight_ioctl(struct DrvReq *req);
unsigned int backlight_cmd_dim(void);
int backlight_cmd_set_default_level(void);
int backlight_cmd_set_level(unsigned int level);
unsigned int backlight_cmd_get_level(void);
unsigned int backlight_cmd_darker(void);
unsigned int backlight_cmd_brighter(void);
int backlight_cmd_on(void);
int backlight_cmd_off(void);

#endif /* BACKLIGHT_H */
