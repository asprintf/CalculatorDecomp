#ifndef LCD_H
#define LCD_H

/* LCD controller driver (29): ARM PL111, and the panel behind it, which is set up over SPI. */

struct DrvReq;
struct NuDriver;
struct Driver;

struct LcdRegs {
    unsigned int timing0;           /* +0x00 */
    unsigned int timing1;           /* +0x04 */
    unsigned int timing2;           /* +0x08 */
    unsigned int timing3;           /* +0x0C */
    unsigned int upper_base;        /* +0x10 */
    unsigned int lower_base;        /* +0x14 */
    unsigned int ctrl;              /* +0x18 */
    unsigned int int_enable;        /* +0x1C */
    unsigned int int_raw;           /* +0x20 */
    unsigned int int_status;        /* +0x24 */
    unsigned int int_clear;         /* +0x28 */
};

#define LCD_REGS ((volatile struct LcdRegs *)0xC0000000u)

#define LCD_CTRL_ENABLE       1u
#define LCD_CTRL_POWER        0x800u
#define LCD_CTRL_VCOMP        0x3000u   /* vertical compare interrupt at the start of the front porch */
#define LCD_INT_VCOMP         8u

struct LcdInfo {
    int height;
    int width;
    int bpp;
};

struct LcdPriv {
    unsigned int on;                /* +0x00 */
    void *framebuffer;              /* +0x04 */
    unsigned int width;             /* +0x08 */
    unsigned int height;            /* +0x0C */
    unsigned int bpp;               /* +0x10 */
    unsigned char panel;            /* +0x14: LCD_PANELS = unknown */
};

/* A command for the panel. */
struct LcdCmd {
    unsigned char cmd;
    unsigned char len;
    unsigned short delay_ms;        /* wait this long afterwards */
    unsigned char data[];           /* up to 15 bytes */
};

#define LCD_PANELS  14

/* panel */
unsigned char lcd_find_panel(const unsigned char *id);
const char *lcd_panel_name(unsigned int panel);
void lcd_panel_read(struct LcdCmd *cmd);
void lcd_panel_detect(struct Driver *drv);
void lcd_panel_write(const struct LcdCmd *cmd);
void lcd_panel_read_reg(int unused, unsigned int reg, unsigned int len);
void lcd_panel_off(void);
void lcd_panel_on(unsigned int ctrl);

/* driver */
void lcd_init(struct Driver *drv);
void lcd_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);

/* client */
struct Driver *lcd_get_handle(void);
int lcd_ioctl(struct DrvReq *req);
unsigned char lcd_cmd_get_panel(void);
int lcd_cmd_off(void);
int lcd_cmd_get_info(struct LcdInfo *out);
void *lcd_cmd_get_framebuffer(void);
unsigned int lcd_cmd_get_width(void);
unsigned int lcd_cmd_get_height(void);
unsigned int lcd_cmd_is_on(void);
int lcd_cmd_on(void);

#endif /* LCD_H */
