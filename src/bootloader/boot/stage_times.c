/* CFLAGS: -Os -fstack-protector */
/* Keep and print how long each boot stage took. */

#include "boot_info.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "os_data.h"
#include "sys_stubs.h"
#include "uart.h"
#include "xmodem.h"

/* which times to print in each stage */
extern const int g_boot_time_shown[3][OS_DATA_TIMES];

/* what os_data_read_log fills in */
struct OsDataLog {
    unsigned short events[OS_DATA_EVENTS];
    unsigned short times[64];
};

void boot_before_jump_hook(void)
{
    struct OsDataLog log;
    unsigned int stage = boot_get_stage();
    unsigned char i;

    os_data_read_log(&log);
    for (i = 0; i < OS_DATA_TIMES; i++) {
        if (g_boot_time_shown[stage][i]) {
            float seconds = (unsigned int)log.times[i] / 100.0f;
            console_printf("%*s: %4.2f seconds\r\n", 16, os_data_cmd_get_time_name(i), seconds);
        }
    }
}

void boot_save_load_time(void)
{
    unsigned int stage = boot_get_stage();
    unsigned short ticks = nu_elapsed_ticks();

    if (stage == 1)
        os_data_cmd_set_time(0, (unsigned short)BOOT_INFO->load_time);
    os_data_cmd_set_time(stage, ticks);
}
