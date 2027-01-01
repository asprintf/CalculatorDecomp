#ifndef PTT_DATA_H
#define PTT_DATA_H

/* PTT Data driver (25): boot data kept in the PTT area, with client wrappers. */

struct Driver;
struct DrvReq;

struct Driver *ptt_get_handle(void);
int ptt_ioctl(struct DrvReq *req);
int ptt_cmd_read_first_u16(unsigned short *out);
void ptt_clear_entry(unsigned int *p);
void ptt_clear_handle(void);
int ptt_cmd_write_entry(unsigned short a, unsigned short b, unsigned int c);
unsigned int ptt_cmd_read_entry(unsigned short *a1, unsigned short *a2, unsigned int *a3);
void ptt_cmd_reload(void);
void ptt_read_last_entry(void *out);
int ptt_append_entry(void *cur_entry, const void *new_entry);

#endif /* PTT_DATA_H */
