#ifndef PTT_DATA_H
#define PTT_DATA_H

/* PTT Data driver (25): boot data kept in the PTT area, with client wrappers. */

struct DrvReq;

void *ptt_get_handle(void);
int ptt_ioctl(struct DrvReq *req);
int ptt_cmd_read_first_u16(unsigned short *out);
void ptt_clear_entry(unsigned int *p);

#endif /* PTT_DATA_H */
