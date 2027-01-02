#ifndef TUNING_H
#define TUNING_H

/* Tuning Data driver (26): values measured in the factory. */

struct DrvReq;

int tuning_ioctl(struct DrvReq *req);
int tuning_cmd_save(void);

#endif /* TUNING_H */
