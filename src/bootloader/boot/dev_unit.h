#ifndef DEV_UNIT_H
#define DEV_UNIT_H

/* Units with a developer certificate. */

int auth_is_dev_boot_unit(void);
int auth_is_dev_unit(void);
void auth_use_dev_cert_key(void);

#endif /* DEV_UNIT_H */
