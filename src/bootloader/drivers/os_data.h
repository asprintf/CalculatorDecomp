#ifndef OS_DATA_H
#define OS_DATA_H

/* OS Data driver (28): a 2 KB page in flash with the minimum OS version, event counters and
   the time each boot stage took. */

struct Driver;
struct DrvReq;

/* what to start next */
#define BOOT_OPTION_OS_LOADER  0
#define BOOT_OPTION_INSTALLER  1
#define BOOT_OPTION_DIAGS      2

/* what the developer certificate allows */
#define DEV_CERT_OFF       0
#define DEV_CERT_DEV_UNIT  1
#define DEV_CERT_DEV_BOOT  2

#define OS_DATA_EVENTS        448
#define OS_DATA_EVENT_NAMES   27
#define OS_DATA_TIMES         8
#define EVENT_FS_AUTO_FORMAT  12

extern struct Driver *g_os_data_handle;

/* driver */
struct OsData;
struct NuDriver;

const char *os_data_event_name(unsigned int event);
int os_data_time_name(struct DrvReq *req);
int os_data_find_last_page(void);
void os_data_set_defaults(struct OsData *data);
void os_data_set_defaults_new(struct OsData *data);
void os_data_load(struct OsData *data);
int os_data_find_free_page(void);
int os_data_save(struct OsData *data);
int os_data_set_boot_option(struct OsData *data, unsigned int val);
int os_data_set_other_installer(struct OsData *data, unsigned int val);
int os_data_count_event(struct OsData *data, unsigned short event);
int os_data_clear_events(struct OsData *data);
int os_data_raise_min_os_version(struct OsData *data, unsigned int version);
int os_data_set_console_port(struct OsData *data, unsigned int port);
int os_data_set_os_fs_blocks(struct OsData *data, unsigned int val);
int os_data_set_dev_cert_level(struct OsData *data, unsigned int val);
int os_data_set_time(struct OsData *data, unsigned char stage, unsigned int ticks);
int os_data_clear_times(struct OsData *data);
int os_data_reset_min_os_version(struct OsData *data);
void os_data_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);

/* client */
void os_data_clear_handle(void);
struct Driver *os_data_get_handle(void);
int os_data_ioctl(struct DrvReq *req);
const char *os_data_cmd_get_time_name(unsigned int stage);
int os_data_cmd_clear_times(void);
int os_data_cmd_set_time(unsigned int stage, unsigned int ticks);
int os_data_cmd_set_dev_cert_level(unsigned int val);
unsigned char os_data_cmd_get_dev_cert_level(void);
int os_data_cmd_set_os_fs_blocks(unsigned int val);
unsigned int os_data_cmd_get_os_fs_blocks(void);
int os_data_cmd_set_console_port(unsigned int port);
unsigned int os_data_cmd_get_console_port(void);
int os_data_cmd_reset_min_os_version(void);
int os_data_cmd_raise_min_os_version(unsigned int version);
unsigned int os_data_cmd_get_min_os_version(void);
const char *os_data_cmd_get_event_name(unsigned int event);
int os_data_cmd_clear_events(void);
int os_data_cmd_count_event(unsigned int event);
int os_data_count_fs_format(void);
int os_data_cmd_read_log(void *buf);
int os_data_read_log(void *buf);
int os_data_cmd_set_other_installer(unsigned int val);
unsigned char os_data_cmd_get_other_installer(void);
int os_data_cmd_set_boot_option(unsigned int val);
unsigned char os_data_cmd_get_boot_option(void);
int os_data_cmd_save(void);
int os_data_cmd_load(void);

#endif /* OS_DATA_H */
