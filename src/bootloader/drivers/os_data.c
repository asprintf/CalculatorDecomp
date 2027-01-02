/* CFLAGS: -Os -fstack-protector */
/* OS Data driver (28): minimum OS version, event counters and boot stage times, kept in flash. */

#include "os_data.h"
#include "auth_tables.h"
#include "drv.h"
#include "libc.h"
#include "nand_client.h"
#include "nand_parts.h"
#include "nand_scan.h"
#include "tuning.h"

#define OS_DATA_MAGIC      0x41544144u   /* "DATA" */
#define OS_DATA_PARTITION  8
#define OS_VERSION_5_0     0x05000000u

struct OsData {
    unsigned int magic;                          /* +0x000 */
    unsigned int boot_option;                    /* +0x004: BOOT_OPTION_* */
    unsigned int other_installer;                /* +0x008: start the second installer */
    unsigned int min_os_version;                 /* +0x00C: packed like boot_get_version_u32 */
    unsigned int os_fs_blocks;                   /* +0x010: blocks of partition 11 the OS file system has */
    unsigned int dev_cert_level;                 /* +0x014: DEV_CERT_* */
    unsigned int console_port;                   /* +0x018 */
    unsigned char unused[996];                   /* +0x01C: 0xFF */
    unsigned short events[OS_DATA_EVENTS];       /* +0x400: how often each event happened */
    unsigned short times[64];                    /* +0x780: ticks of each boot stage */
};

struct OsDataNames {
    const char *events[OS_DATA_EVENT_NAMES];
    const char *times[OS_DATA_TIMES];
};

extern const struct OsDataNames g_os_data_names;

const char *os_data_event_name(unsigned int event)
{
    if (event >= OS_DATA_EVENT_NAMES)
        return "Unknown Event";
    return g_os_data_names.events[event];
}

int os_data_time_name(struct DrvReq *req)
{
    unsigned char stage = req->arg0;

    if (stage >= OS_DATA_TIMES) {
        req->arg1 = 0;
        return -6;
    }
    req->arg1 = (unsigned int)g_os_data_names.times[stage];
    return 0;
}

/* address of the page written last, or -1. The first page of the partition belongs to the tuning data. */
int os_data_find_last_page(void)
{
    unsigned int start = nand_part_cmd_get_start(OS_DATA_PARTITION);
    unsigned int blocks = nand_part_cmd_get_blocks(OS_DATA_PARTITION);
    unsigned int block = nand_find_last_used_block(nand_get_page_size() + start, blocks);
    int page = nand_find_erased_page(block);

    if (page == -1)
        return nand_block_align_down(block) + nand_get_block_size() - nand_get_page_size();
    if (page == block)
        return -1;
    return page - nand_get_page_size();
}

void os_data_set_defaults(struct OsData *data)
{
    data->magic = OS_DATA_MAGIC;
    data->min_os_version = OS_VERSION_5_0;
    data->boot_option = 0;
    data->other_installer = 0;
    data->console_port = 0;
    memset(data->unused, 0xFF, sizeof data->unused);
    memset(data->events, 0, sizeof data->events + sizeof data->times);
}

void os_data_set_defaults_new(struct OsData *data)
{
    os_data_set_defaults(data);
    data->boot_option = BOOT_OPTION_DIAGS;
}

void os_data_load(struct OsData *data)
{
    int page = os_data_find_last_page();

    if (page == -1)
        os_data_set_defaults_new(data);
    else if (nand_read_units(page, data, sizeof *data) == 0)
        os_data_set_defaults(data);
}

int os_data_find_free_page(void)
{
    unsigned int start = nand_part_cmd_get_start(OS_DATA_PARTITION);
    unsigned int blocks = nand_part_cmd_get_blocks(OS_DATA_PARTITION);

    return nand_find_erased_page(nand_find_first_free_block(nand_get_page_size() + start, blocks));
}

/* write a new copy; when the partition is full, the tuning driver starts it over. */
int os_data_save(struct OsData *data)
{
    unsigned int start = nand_part_cmd_get_start(OS_DATA_PARTITION);
    int page = os_data_find_free_page();

    if (page == -1) {
        tuning_cmd_save();
        page = nand_get_page_size() + start;
    }
    if (nand_write_units(page, data, sizeof *data) == sizeof *data)
        return 0;
    os_data_load(data);
    return -1;
}

int os_data_set_boot_option(struct OsData *data, unsigned int val)
{
    unsigned int old = data->boot_option;
    int rc;

    if (old == val)
        return 0;
    data->boot_option = val;
    rc = os_data_save(data);
    if (rc != 0)
        data->boot_option = old;
    return rc;
}

int os_data_set_other_installer(struct OsData *data, unsigned int val)
{
    unsigned int old = data->other_installer;
    int rc;

    if (old == val)
        return 0;
    data->other_installer = val;
    rc = os_data_save(data);
    if (rc != 0)
        data->other_installer = old;
    return rc;
}

int os_data_count_event(struct OsData *data, unsigned short event)
{
    data->events[event]++;
    return os_data_save(data);
}

int os_data_clear_events(struct OsData *data)
{
    memset(data->events, 0, sizeof data->events);
    return os_data_save(data);
}

/* the minimum version can only go up. */
int os_data_raise_min_os_version(struct OsData *data, unsigned int version)
{
    if (version <= data->min_os_version)
        return 0;
    data->min_os_version = version;
    return os_data_save(data);
}

int os_data_set_console_port(struct OsData *data, unsigned int port)
{
    unsigned int old = data->console_port;
    int rc;

    if (old == port)
        return 0;
    data->console_port = port;
    rc = os_data_save(data);
    if (rc != 0)
        data->console_port = old;
    return rc;
}

int os_data_set_os_fs_blocks(struct OsData *data, unsigned int val)
{
    unsigned int old = data->os_fs_blocks;
    int rc;

    if (old == val)
        return 0;
    data->os_fs_blocks = val;
    rc = os_data_save(data);
    if (rc != 0)
        data->os_fs_blocks = old;
    return rc;
}

int os_data_set_dev_cert_level(struct OsData *data, unsigned int val)
{
    unsigned int old = data->dev_cert_level;
    int rc;

    if (old == val)
        return 0;
    data->dev_cert_level = val;
    rc = os_data_save(data);
    if (rc != 0)
        data->dev_cert_level = old;
    return rc;
}

int os_data_set_time(struct OsData *data, unsigned char stage, unsigned int ticks)
{
    if (stage >= OS_DATA_TIMES)
        return -1;
    data->times[stage] = ticks;
    return os_data_save(data);
}

int os_data_clear_times(struct OsData *data)
{
    memset(data->times, 0, sizeof data->times);
    return os_data_save(data);
}

/* only developer units may go back to an older OS. */
int os_data_reset_min_os_version(struct OsData *data)
{
    if (!auth_is_dev_mode())
        return 0;
    data->min_os_version = OS_VERSION_5_0;
    return os_data_save(data);
}

void os_data_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct OsData *data = ((struct Driver *)nu->info)->priv;

    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
    case 0x3ED:
        os_data_load(data);
        break;
    case 7:
    case 100:
    case 101:
        break;
    case 0x3EE:
        req->status = os_data_save(data);
        break;
    case 0x3E9:
        req->arg0 = data->boot_option;
        break;
    case 0x3EA:
        req->status = os_data_set_boot_option(data, req->arg0);
        break;
    case 0x3EB:
        req->arg0 = data->other_installer;
        break;
    case 0x3EC:
        req->status = os_data_set_other_installer(data, req->arg0);
        break;
    case 0x3EF:
        memcpy((void *)req->arg1, data->events, sizeof data->events + sizeof data->times);
        break;
    case 0x3F0:
        req->status = os_data_count_event(data, req->arg0);
        break;
    case 0x3F1:
        req->status = os_data_clear_events(data);
        break;
    case 0x3F2:
        req->arg1 = (unsigned int)os_data_event_name((unsigned short)req->arg0);
        break;
    case 0x3F3:
        req->arg0 = data->min_os_version;
        break;
    case 0x3F4:
        req->status = os_data_raise_min_os_version(data, req->arg0);
        break;
    case 0x3F5:
        req->status = os_data_reset_min_os_version(data);
        break;
    case 0x3FA:
        req->arg0 = data->console_port;
        break;
    case 0x3FB:
        req->status = os_data_set_console_port(data, req->arg0);
        break;
    case 0x3F6:
        req->arg0 = data->os_fs_blocks;
        break;
    case 0x3F7:
        req->status = os_data_set_os_fs_blocks(data, req->arg0);
        break;
    case 0x3F8:
        req->arg0 = data->dev_cert_level;
        break;
    case 0x3F9:
        req->status = os_data_set_dev_cert_level(data, req->arg0);
        break;
    case 0x3FC:
        req->status = os_data_set_time(data, req->arg0, req->arg1);
        break;
    case 0x3FD:
        req->status = os_data_clear_times(data);
        break;
    case 0x3FE:
        req->status = os_data_time_name(req);
        break;
    default:
        req->status = -6;
        break;
    }
}
