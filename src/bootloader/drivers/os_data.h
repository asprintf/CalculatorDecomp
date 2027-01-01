#ifndef OS_DATA_H
#define OS_DATA_H

/* OS Data driver (28): a 2 KB page in flash with the minimum OS version, event counters and
   the time each boot stage took. Fields and commands of unknown meaning are named by offset. */

struct Driver;
struct DrvReq;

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
int os_data_set_04(struct OsData *data, unsigned int val);
int os_data_set_08(struct OsData *data, unsigned int val);
int os_data_count_event(struct OsData *data, unsigned short event);
int os_data_clear_events(struct OsData *data);
int os_data_raise_min_os_version(struct OsData *data, unsigned int version);
int os_data_set_console_port(struct OsData *data, unsigned int port);
int os_data_set_10(struct OsData *data, unsigned int val);
int os_data_set_14(struct OsData *data, unsigned int val);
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
int os_data_cmd_set_14(unsigned int val);
unsigned char os_data_cmd_get_14(void);
int os_data_cmd_set_10(unsigned int val);
unsigned int os_data_cmd_get_10(void);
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
int os_data_cmd_set_08(unsigned int val);
unsigned char os_data_cmd_get_08(void);
int os_data_cmd_set_04(unsigned int val);
unsigned char os_data_cmd_get_04(void);
int os_data_cmd_save(void);
int os_data_cmd_load(void);

#endif /* OS_DATA_H */
