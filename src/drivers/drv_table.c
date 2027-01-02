/* CFLAGS: -Os */
/* Device table: one descriptor per driver, registered in
   g_init_tbl_start order by drv_init_all. Descriptors are followed by driver private data. */

#include "drv_table.h"
#include "gpio.h"
#include "pmu.h"
#include "pmu_priv.h"
#include "serial.h"
#include "uart.h"
#include "model.h"
#include "serial_flash.h"

#define GPIO_BASE          0x90000000u
#define UART1_BASE         0x90020000u
#define UART2_BASE         0x90070000u
#define SERIAL_FLASH_BASE  0xB8000000u

struct Driver g_drv_crypt_sha = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = return_one,
    .id = 14u,
    .name = "crypt_sha",
    .ioctl = crypt_sha_drv_ioctl,
};

struct Driver g_drv_efuse = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .id = 17u,
    .name = "efuse",
    .ioctl = efuse_drv_ioctl,
};

struct Driver g_drv_gpio = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .priv = &g_gpio_priv,
    .id = 18u,
    .name = "gpio",
    .ioctl = gpio_drv_ioctl,
};

/* GPIO number table (GPIOs 0..39; 0x28 looks like "none"). What the index means is not known. */
static unsigned char g_gpio_pin_map[36] = {
    0x00, 0x00, 0x02, 0x04, 0x06, 0x10, 0x11, 0x12, 0x13, 0x16, 0x16, 0x28,
    0x19, 0x1A, 0x1A, 0x28, 0x05, 0x07, 0x1B, 0x1B, 0x1C, 0x1C, 0x17, 0x18,
    0x28, 0x01, 0x03, 0x14, 0x1D, 0x1F, 0x20, 0x21, 0x22
};

struct GpioPriv g_gpio_priv = { g_gpio_pin_map, GPIO_BASE, 0u };

struct Driver g_drv_mf_data = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .priv = &g_mf_data_priv,
    .pool_ids = { 3u, 0u },
    .id = 23u,
    .name = "mf-data{default}",
    .ioctl = mf_data_drv_ioctl,
};

static unsigned int g_mf_data_default[13] = {
    0x0u, 0x6E65u, 0x0u, 0x180u,
    0x0u, 0x0u, 0x0u, 0x0u,
    0x0u, 0xE1u, 0x0u, 0x95u,
    0x19u
};

struct MfDataPriv g_mf_data_priv = { g_mf_data_state, g_mf_data_default, 0u };

struct Driver g_drv_sdram = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .id = 22u,
    .name = "MEMC-FTDDR3030",
    .ioctl = sdram_drv_ioctl,
};

struct Driver g_drv_nand = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = cx2_nand_hw_probe,
    .priv = &g_nand_priv,
    .reports_busy = 1u,
    .id = 8u,
    .name = "Serial NAND Flash",
    .ioctl = nand_drv_ioctl,
};

/* default flash partition values, in blocks; nand_part_locate_all works out where each one starts. */
unsigned int g_nand_part_blocks[14] = { 1u, 4u, 1u, 1u, 1u, 3u, 8u, 8u, 2u, 5u, 2u, 192u, 1u, 0u };

struct Driver g_drv_nand_parts = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .id = 24u,
    .name = "Flash Partition Manager",
    .ioctl = nand_part_drv_ioctl,
};

struct Driver g_drv_pmu = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .priv = &g_pmu_priv,
    .reports_busy = 1u,
    .id = 15u,
    .name = "Aladdin PMU",
    .ioctl = pmu_drv_ioctl,
};

struct PmuPriv g_pmu_priv = {
    .periph_bits = {
        0x12, 0x90, 0x91, 0xFF, 0x14, 0x92, 0x93, 0x89, 0x13, 0x86, 0x85, 0x0E, 0x0F, 0x0B, 0xFF,
        0x08, 0x04, 0x10, 0xFF, 0x06, 0x06, 0xFF, 0xFF, 0xFF, 0xFF, 0x0D, 0x07, 0x87, 0x11
    },
    .wakeup_bits = {
        0x12, 0x08, 0xFF, 0xFF, 0xFF, 0xFF, 0x14, 0x15, 0x1B, 0xFF, 0xFF, 0x13, 0x11, 0xFF, 0xFF, 0x16, 0x1A
    },
    .bytes_2e = { 0, 1, 2, 3 },
    .wakeup_enable = 0x40000u,
};

struct Driver g_drv_ptt_data = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .priv = g_ptt_data_priv,
    .id = 25u,
    .name = "PTT Data Aladdin",
    .ioctl = ptt_drv_ioctl,
};

struct Driver g_drv_serial2 = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .priv = &g_serial2_priv,
    .reports_busy = 1u,
    .id = 7u,
    .sub_id = 1u,
    .name = "Serial Port 2",
    .ioctl = serial_drv_ioctl,
    .base = UART2_BASE,
};

struct Driver g_drv_serial1 = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = return_one,
    .priv = &g_serial1_priv,
    .reports_busy = 1u,
    .id = 7u,
    .name = "Serial Port 1",
    .ioctl = serial_drv_ioctl,
    .base = UART1_BASE,
};

struct SerialPriv g_serial2_priv = {
    .regs = (volatile unsigned int *)UART2_BASE,
    .irq = 2u,
    .tx_size = 0x1000u,
    .rx_size = 0x200u,
    .field_88 = 1u,
    .baud = 115200u,
    .word_len = UART_LCRH_8BIT,
};

struct SerialPriv g_serial1_priv = {
    .regs = (volatile unsigned int *)UART1_BASE,
    .irq = 1u,
    .tx_size = 0x1000u,
    .rx_size = 0x200u,
    .field_88 = 1u,
    .baud = 115200u,
    .word_len = UART_LCRH_8BIT,
};

struct Driver g_drv_serial_flash = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = thunk_is_aladdin,
    .priv = &g_serial_flash_priv,
    .id = 16u,
    .name = "Serial Flash Controller",
    .ioctl = sfc_drv_ioctl,
};

struct SerialFlashPriv g_serial_flash_priv = {
    .regs = (volatile unsigned int *)SERIAL_FLASH_BASE,
    .read_fifo = sfc_read_fifo,
    .write_fifo = sfc_write_fifo,
    .write_cmd_regs = sfc_write_cmd_regs,
    .xip = 1,
    .clk_mode = 1u,
    .clk_div = 1u,
};

struct Driver g_drv_timer = {
    .init = drv_register_and_init,
    .close = drv_close,
    .present = return_one,
    .id = 6u,
    .name = "timer",
    .ioctl = timer_drv_ioctl,
};

/* Registration order. */
struct Driver *g_init_tbl_start[13] = {
    &g_drv_timer,
    &g_drv_serial1,
    &g_drv_serial2,
    &g_drv_pmu,
    &g_drv_serial_flash,
    &g_drv_gpio,
    &g_drv_nand,
    &g_drv_crypt_sha,
    &g_drv_nand_parts,
    &g_drv_mf_data,
    &g_drv_efuse,
    &g_drv_sdram,
    &g_drv_ptt_data,
};
