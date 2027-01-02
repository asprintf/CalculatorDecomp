/* CFLAGS: -Os -fstack-protector */
/* Commands for the LCD panel. They go over SPI in words of 9 bits: the top bit is 0 for a command, 1 for data. */

#include "lcd.h"
#include "backlight.h"
#include "debug_log.h"
#include "drv.h"
#include "libc.h"
#include "spi.h"
#include "timer.h"

#define LCD_SPI        0
#define LCD_WORDS      16
#define LCD_DATA       0x100

/* Commands of the Sitronix ST7789 panel controller. */
#define LCD_SOFT_RESET       0x01
#define LCD_READ_ID          0x04
#define LCD_SLEEP_IN         0x10
#define LCD_SLEEP_OUT        0x11
#define LCD_INVERSION_ON     0x21
#define LCD_GAMMA_CURVE      0x26
#define LCD_DISPLAY_OFF      0x28
#define LCD_DISPLAY_ON       0x29
#define LCD_COLUMNS          0x2A
#define LCD_ROWS             0x2B
#define LCD_WRITE_MEMORY     0x2C
#define LCD_MEMORY_ACCESS    0x36
#define LCD_PIXEL_FORMAT     0x3A
#define LCD_RAM_CTRL         0xB0
#define LCD_RGB_CTRL         0xB1
#define LCD_PORCH            0xB2
#define LCD_GATE_VOLTAGE     0xB7
#define LCD_GATE_TIMING      0xB8
#define LCD_VCOM             0xBB
#define LCD_LCM_CTRL         0xC0
#define LCD_VDV_VRH_ENABLE   0xC2
#define LCD_VRH              0xC3
#define LCD_VDV              0xC4
#define LCD_VCOM_OFFSET      0xC5
#define LCD_FRAME_RATE       0xC6
#define LCD_POWER_CTRL       0xD0
#define LCD_CMD_D2           0xD2
#define LCD_CMD_D6           0xD6
#define LCD_ENABLE_TABLE_2   0xDF
#define LCD_GAMMA_POSITIVE   0xE0
#define LCD_GAMMA_NEGATIVE   0xE1
#define LCD_SPI_READ         0xE7
#define LCD_EQUALIZE         0xE9

static const struct LcdCmd default_soft_reset = { LCD_SOFT_RESET, 0, 120, { 0 } };
static const struct LcdCmd default_sleep_out = { LCD_SLEEP_OUT, 0, 120, { 0 } };
static const struct LcdCmd default_memory_access = { LCD_MEMORY_ACCESS, 1, 0, { 0x48 } };
static const struct LcdCmd default_pixel_format = { LCD_PIXEL_FORMAT, 1, 0, { 0x66 } };
static const struct LcdCmd default_ram_ctrl = { LCD_RAM_CTRL, 2, 0, { 0x11, 0xF0 } };
static const struct LcdCmd default_rgb_ctrl = { LCD_RGB_CTRL, 3, 0, { 0x60, 0x08, 0x1F } };
static const struct LcdCmd default_porch = { LCD_PORCH, 5, 0, { 0x0C, 0x0C, 0x00, 0x33, 0x33 } };
static const struct LcdCmd default_gate_voltage = { LCD_GATE_VOLTAGE, 1, 0, { 0x35 } };
static const struct LcdCmd default_vcom = { LCD_VCOM, 1, 0, { 0x0B } };
static const struct LcdCmd default_lcm_ctrl = { LCD_LCM_CTRL, 1, 0, { 0x20 } };
static const struct LcdCmd default_vdv_vrh_enable = { LCD_VDV_VRH_ENABLE, 1, 0, { 0x01 } };
static const struct LcdCmd default_vrh = { LCD_VRH, 1, 0, { 0x27 } };
static const struct LcdCmd default_vdv = { LCD_VDV, 1, 0, { 0x20 } };
static const struct LcdCmd default_vcom_offset = { LCD_VCOM_OFFSET, 1, 0, { 0x1F } };
static const struct LcdCmd default_frame_rate = { LCD_FRAME_RATE, 1, 0, { 0x17 } };
static const struct LcdCmd default_power_ctrl = { LCD_POWER_CTRL, 2, 0, { 0xA4, 0xA1 } };
static const struct LcdCmd default_cmd_d2 = { LCD_CMD_D2, 1, 0, { 0x4C } };
static const struct LcdCmd default_gamma_positive = { LCD_GAMMA_POSITIVE, 14, 0,
    { 0xF0, 0x00, 0x14, 0x10, 0x13, 0x2C, 0x39, 0x43, 0x4B, 0x09, 0x16, 0x14, 0x18, 0x22 } };
static const struct LcdCmd default_gamma_negative = { LCD_GAMMA_NEGATIVE, 14, 0,
    { 0xF0, 0x00, 0x14, 0x10, 0x13, 0x0B, 0x40, 0x55, 0x50, 0x0C, 0x17, 0x14, 0x23, 0x22 } };
static const struct LcdCmd default_equalize = { LCD_EQUALIZE, 3, 0, { 0x11, 0x11, 0x08 } };
static const struct LcdCmd default_gamma_curve = { LCD_GAMMA_CURVE, 1, 0, { 0x02 } };
static const struct LcdCmd default_display_on = { LCD_DISPLAY_ON, 0, 150, { 0 } };
static const struct LcdCmd lxd_ips_sleep_out = { LCD_SLEEP_OUT, 0, 120, { 0 } };
static const struct LcdCmd lxd_ips_pixel_format = { LCD_PIXEL_FORMAT, 1, 0, { 0x66 } };
static const struct LcdCmd lxd_ips_porch = { LCD_PORCH, 5, 0, { 0x0C, 0x0C, 0x00, 0x33, 0x33 } };
static const struct LcdCmd lxd_ips_gate_voltage = { LCD_GATE_VOLTAGE, 1, 0, { 0x77 } };
static const struct LcdCmd lxd_ips_vcom = { LCD_VCOM, 1, 0, { 0x0B } };
static const struct LcdCmd lxd_ips_vdv_vrh_enable = { LCD_VDV_VRH_ENABLE, 1, 0, { 0x01 } };
static const struct LcdCmd lxd_ips_vrh = { LCD_VRH, 1, 0, { 0x13 } };
static const struct LcdCmd lxd_ips_vcom_offset = { LCD_VCOM_OFFSET, 1, 0, { 0x2E } };
static const struct LcdCmd lxd_ips_frame_rate = { LCD_FRAME_RATE, 1, 0, { 0x0F } };
static const struct LcdCmd lxd_ips_power_ctrl = { LCD_POWER_CTRL, 2, 0, { 0xA4, 0xA1 } };
static const struct LcdCmd lxd_ips_cmd_d6 = { LCD_CMD_D6, 1, 0, { 0xA1 } };
static const struct LcdCmd lxd_ips_gamma_positive = { LCD_GAMMA_POSITIVE, 14, 0,
    { 0xF0, 0x05, 0x0A, 0x07, 0x09, 0x07, 0x32, 0x44, 0x4A, 0x39, 0x16, 0x18, 0x2E, 0x32 } };
static const struct LcdCmd lxd_ips_gamma_negative = { LCD_GAMMA_NEGATIVE, 14, 0,
    { 0x12, 0x08, 0x0C, 0x09, 0x06, 0x23, 0x31, 0x43, 0x49, 0x25, 0x11, 0x10, 0x27, 0x29 } };
static const struct LcdCmd lxd_ips_equalize = { LCD_EQUALIZE, 3, 0, { 0x07, 0x07, 0x03 } };
static const struct LcdCmd lxd_ips_inversion_on = { LCD_INVERSION_ON, 0, 0, { 0 } };
static const struct LcdCmd lxd_ips_display_on = { LCD_DISPLAY_ON, 0, 0, { 0 } };
static const struct LcdCmd lxd_ips_write_memory = { LCD_WRITE_MEMORY, 0, 120, { 0 } };
static const struct LcdCmd gp_ips_memory_access = { LCD_MEMORY_ACCESS, 1, 0, { 0x08 } };
static const struct LcdCmd gp_ips_pixel_format = { LCD_PIXEL_FORMAT, 1, 0, { 0x66 } };
static const struct LcdCmd gp_ips_porch = { LCD_PORCH, 5, 0, { 0x0C, 0x0C, 0x00, 0x33, 0x33 } };
static const struct LcdCmd gp_ips_gate_voltage = { LCD_GATE_VOLTAGE, 1, 0, { 0x66 } };
static const struct LcdCmd gp_ips_gate_timing = { LCD_GATE_TIMING, 4, 0, { 0x2A, 0x2B, 0x10, 0xF5 } };
static const struct LcdCmd gp_ips_equalize = { LCD_EQUALIZE, 3, 0, { 0x05, 0x0E, 0x05 } };
static const struct LcdCmd gp_ips_vcom = { LCD_VCOM, 1, 0, { 0x14 } };
static const struct LcdCmd gp_ips_lcm_ctrl = { LCD_LCM_CTRL, 1, 0, { 0x2C } };
static const struct LcdCmd gp_ips_vdv_vrh_enable = { LCD_VDV_VRH_ENABLE, 1, 0, { 0x01 } };
static const struct LcdCmd gp_ips_vrh = { LCD_VRH, 1, 0, { 0x15 } };
static const struct LcdCmd gp_ips_vcom_offset = { LCD_VCOM_OFFSET, 1, 0, { 0x20 } };
static const struct LcdCmd gp_ips_frame_rate = { LCD_FRAME_RATE, 1, 0, { 0xEF } };
static const struct LcdCmd gp_ips_power_ctrl = { LCD_POWER_CTRL, 2, 0, { 0xA4, 0xA1 } };
static const struct LcdCmd gp_ips_gamma_positive = { LCD_GAMMA_POSITIVE, 14, 0,
    { 0xC0, 0x0C, 0x17, 0x06, 0x03, 0x02, 0x35, 0x43, 0x4B, 0x37, 0x12, 0x12, 0x2E, 0x32 } };
static const struct LcdCmd gp_ips_gamma_negative = { LCD_GAMMA_NEGATIVE, 14, 0,
    { 0xC0, 0x0C, 0x17, 0x06, 0x03, 0x02, 0x35, 0x43, 0x4B, 0x37, 0x12, 0x12, 0x2E, 0x32 } };
static const struct LcdCmd gp_ips_ram_ctrl = { LCD_RAM_CTRL, 2, 0, { 0x10, 0xF0 } };
static const struct LcdCmd gp_ips_rgb_ctrl = { LCD_RGB_CTRL, 3, 0, { 0x00, 0x08, 0x14 } };
static const struct LcdCmd gp_ips_columns = { LCD_COLUMNS, 4, 0, { 0x00, 0x00, 0x00, 0xEF } };
static const struct LcdCmd gp_ips_rows = { LCD_ROWS, 4, 0, { 0x00, 0x00, 0x01, 0x3F } };
static const struct LcdCmd gp_ips_inversion_on = { LCD_INVERSION_ON, 0, 0, { 0 } };
static const struct LcdCmd gp_ips_display_on = { LCD_DISPLAY_ON, 0, 150, { 0 } };

static const struct LcdCmd *g_lcd_default_init[] = {
    &default_soft_reset, &default_sleep_out, &default_memory_access, &default_pixel_format, &default_ram_ctrl,
    &default_rgb_ctrl, &default_porch, &default_gate_voltage, &default_vcom, &default_lcm_ctrl,
    &default_vdv_vrh_enable, &default_vrh, &default_vdv, &default_vcom_offset, &default_frame_rate,
    &default_power_ctrl, &default_cmd_d2, &default_gamma_positive, &default_gamma_negative, &default_equalize,
    &default_gamma_curve, &default_display_on, 0,
};

static const struct LcdCmd *g_lcd_lxd_ips_init[] = {
    &default_soft_reset, &lxd_ips_sleep_out, &default_memory_access, &lxd_ips_pixel_format, &default_ram_ctrl,
    &default_rgb_ctrl, &lxd_ips_porch, &lxd_ips_gate_voltage, &lxd_ips_vcom, &default_lcm_ctrl,
    &lxd_ips_vdv_vrh_enable, &lxd_ips_vrh, &lxd_ips_vcom_offset, &lxd_ips_frame_rate, &lxd_ips_power_ctrl,
    &lxd_ips_cmd_d6, &lxd_ips_gamma_positive, &lxd_ips_gamma_negative, &lxd_ips_equalize, &lxd_ips_inversion_on,
    &lxd_ips_display_on, &lxd_ips_write_memory, 0,
};

static const struct LcdCmd *g_lcd_gp_ips_init[] = {
    &default_soft_reset, &default_sleep_out, &gp_ips_memory_access, &gp_ips_pixel_format, &gp_ips_porch,
    &gp_ips_gate_voltage, &gp_ips_gate_timing, &gp_ips_equalize, &gp_ips_vcom, &gp_ips_lcm_ctrl,
    &gp_ips_vdv_vrh_enable, &gp_ips_vrh, &gp_ips_vcom_offset, &gp_ips_frame_rate, &gp_ips_power_ctrl,
    &gp_ips_gamma_positive, &gp_ips_gamma_negative, &gp_ips_ram_ctrl, &gp_ips_rgb_ctrl, &gp_ips_columns,
    &gp_ips_rows, &gp_ips_inversion_on, &gp_ips_display_on, 0,
};

static const unsigned char g_lcd_panel_ids[LCD_PANELS] = {
    0x85, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x11, 0x16, 0x21, 0x12, 0x22, 0x35, 0x13,
};

static const char *const g_lcd_panel_names[LCD_PANELS] = {
    "Giant Plus", "SGD TN", "Jenson TN", "GP TN", "LXD TN", "LXD IPS", "Holitech TN",
    "SGD IPS", "Holitech IPS", "SGD CTC", "Jenson IPS", "Jenson CTC", "Three Five TN", "GP IPS",
};

/* panels that need other commands than g_lcd_default_init */
static const struct LcdCmd **const g_lcd_panel_inits[LCD_PANELS] = {
    [5] = g_lcd_lxd_ips_init,
    [13] = g_lcd_gp_ips_init,
};

static struct LcdCmd g_lcd_read_id = { LCD_READ_ID, 3, 0, { 0, 0, 0 } };
static const struct LcdCmd **g_lcd_init = g_lcd_default_init;      /* commands in use */

static const struct LcdCmd g_lcd_display_off = { LCD_DISPLAY_OFF, 0, 0, { 0 } };
static const struct LcdCmd g_lcd_sleep_in = { LCD_SLEEP_IN, 0, 0, { 0 } };

/* to read a register of the second table */
static struct LcdCmd g_lcd_enable_table_2 = { LCD_ENABLE_TABLE_2, 4, 0, { 0x5A, 0x69, 0x02, 0x01 } };
static struct LcdCmd g_lcd_spi_read_on = { LCD_SPI_READ, 1, 0, { 1 } };
static struct LcdCmd g_lcd_read_reg = { LCD_VCOM_OFFSET, 1, 0, { 0, 0, 0, 0, 0 } };
static struct LcdCmd g_lcd_spi_read_off = { LCD_SPI_READ, 1, 0, { 0 } };

unsigned int g_lcd_unused = 1;      /* nothing uses it */

void lcd_panel_write(const struct LcdCmd *cmd)
{
    struct SpiConfig config;
    unsigned short tx[LCD_WORDS];
    unsigned short rx[LCD_WORDS];
    unsigned short i;

    memset(&config, 0, sizeof(config));
    spi_cmd_get_default_config(&config, LCD_SPI);
    config.clock = 1000000;
    config.bits = 9;
    memset(tx, 0, sizeof(tx));
    tx[0] = cmd->cmd;
    for (i = 0; i < cmd->len; i++)
        tx[i + 1] = cmd->data[i] | LCD_DATA;
    memset(rx, 0, sizeof(rx));
    spi_cmd_set_config(&config, LCD_SPI);
    spi_cmd_transfer(tx, rx, cmd->len + 1, LCD_SPI);
}

void lcd_panel_on(unsigned int ctrl)
{
    unsigned short i;

    delay_ms_thunk(10);
    LCD_REGS->ctrl = ctrl | LCD_CTRL_ENABLE;
    delay_ms_thunk(1);
    LCD_REGS->ctrl |= LCD_CTRL_POWER;
    delay_ms_thunk(1);
    for (i = 0; g_lcd_init[i]; i++) {
        lcd_panel_write(g_lcd_init[i]);
        if (g_lcd_init[i]->delay_ms)
            delay_ms_thunk(g_lcd_init[i]->delay_ms);
    }
}

/* index of the panel, LCD_PANELS if it is not there. Panels 0 and 13 have the same id. */
unsigned char lcd_find_panel(const unsigned char *id)
{
    unsigned char i;

    for (i = 0; i < LCD_PANELS; i++) {
        if (g_lcd_panel_ids[i] == id[1]) {
            if (i == 0)
                return id[0] == 6 ? 13 : 0;
            return i;
        }
    }
    return i;
}

const char *lcd_panel_name(unsigned int panel)
{
    const char *name;

    if (panel >= LCD_PANELS)
        return "Unknown Display";
    name = g_lcd_panel_names[panel];
    return name ? name : "Unknown Display";
}

/* read a register that is normally hidden and print it. */
void lcd_panel_read_reg(int unused, unsigned int reg, unsigned int len)
{
    (void)unused;
    lcd_panel_write(&g_lcd_enable_table_2);
    lcd_panel_write(&g_lcd_spi_read_on);
    g_lcd_read_reg.cmd = reg;
    g_lcd_read_reg.len = len;
    lcd_panel_read(&g_lcd_read_reg);
    lcd_panel_write(&g_lcd_spi_read_off);
    debug_log("../device/display/lcdc/src/lcdc_helpers.c", 254, 0x02000001, 2,
              "LCDC Cmd: 0x%x Values 0x%02x%02x%02x%02x%02x\r\n", reg, g_lcd_read_reg.data[0],
              g_lcd_read_reg.data[1], g_lcd_read_reg.data[2], g_lcd_read_reg.data[3],
              g_lcd_read_reg.data[4]);
}

void lcd_panel_off(void)
{
    backlight_cmd_off();
    lcd_panel_write(&g_lcd_display_off);
    lcd_panel_write(&g_lcd_sleep_in);
    delay_ms_thunk(15);
    LCD_REGS->ctrl &= ~LCD_CTRL_POWER;
    delay_ms_thunk(100);
    LCD_REGS->ctrl &= ~LCD_CTRL_ENABLE;
}

/* send a command and read cmd->len bytes to cmd->data. */
void lcd_panel_read(struct LcdCmd *cmd)
{
    struct SpiConfig config;
    unsigned short tx[LCD_WORDS];
    unsigned short rx[LCD_WORDS];
    unsigned short i;

    memset(&config, 0, sizeof(config));
    spi_cmd_get_default_config(&config, LCD_SPI);
    config.clock = 1000000;
    config.bits = 9;
    spi_cmd_set_config(&config, LCD_SPI);
    memset(tx, 0, sizeof(tx));
    tx[0] = cmd->cmd;
    memset(rx, 0, sizeof(rx));
    spi_cmd_transfer(tx, rx, cmd->len + 1, LCD_SPI);
    if (cmd->len == 1) {
        cmd->data[0] = rx[1] >> 1;
    } else {        /* longer answers start one bit later */
        cmd->data[0] = rx[1];
        cmd->data[1] = rx[2] >> 1;
        for (i = 2; i < cmd->len; i++) {
            unsigned int hi = rx[i];
            unsigned int lo = rx[i + 1];
            cmd->data[i] = (hi << 7) | (lo >> 2);
        }
    }
}

/* read the id of the panel and choose the commands for it. */
void lcd_panel_detect(struct Driver *drv)
{
    struct LcdPriv *lcd = drv->priv;

    lcd_panel_read(&g_lcd_read_id);
    lcd->panel = lcd_find_panel(g_lcd_read_id.data);
    if (lcd->panel < LCD_PANELS && g_lcd_panel_inits[lcd->panel])
        g_lcd_init = g_lcd_panel_inits[lcd->panel];
    else
        g_lcd_init = g_lcd_default_init;
    debug_log("../device/display/lcdc/src/lcdc_helpers.c", 241, 0x02000001, 2, "Display: %s(0x%02x, 0x%02x, 0x%02x)\n",
              lcd_panel_name(lcd->panel), g_lcd_read_id.data[0], g_lcd_read_id.data[1],
              g_lcd_read_id.data[2]);
}
