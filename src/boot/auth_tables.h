#ifndef AUTH_TABLES_H
#define AUTH_TABLES_H

/* Root key tables: production or development set, chosen at run time. */

void *auth_get_root_table(void);
unsigned char *auth_get_entry(unsigned int idx);
int auth_is_dev_mode(void);
int auth_entry_size(void);
void auth_set_prod_tables(void *root, void *entries);
void auth_set_dev_tables(void *root, void *entries);
void auth_toggle_dev_mode(void);
void auth_clear_dev_mode(void);
void auth_set_dev_mode(void);
void auth_toggle_table_mode(void);
void init_auth_tables(void);

#endif /* AUTH_TABLES_H */
