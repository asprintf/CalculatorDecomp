/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Root key tables: production or development set, chosen at run time. */

#include "drv.h"
#include "rom_misc.h"

struct AuthTables {
    int use_dev;
    int mode;
    void *prod_root;
    void *dev_root;
    unsigned char *prod_entries;
    unsigned char *dev_entries;
};

extern struct AuthTables g_auth;
extern void auth_set_dev_tables(void *root, void *entries);

/* select prod mode and set prod/dev root table pointers. */
void auth_set_prod_tables(void *root, void *entries)
{
    g_auth.mode = 0;
    if (root)
        g_auth.prod_root = root;
    if (entries)
        g_auth.dev_root = entries;
}

/* select dev mode and set prod/dev entry table pointers. */
void auth_set_dev_tables(void *root, void *entries)
{
    g_auth.mode = 1;
    if (root)
        g_auth.prod_entries = root;
    if (entries)
        g_auth.dev_entries = entries;
}

void *auth_get_root_table(void)
{
    if (g_auth.use_dev) {
        if (g_auth.dev_root)
            return g_auth.dev_root;
    }
    return g_auth.prod_root;
}

/* return pointer to auth entry idx (0..31), stride 0x10E bytes. */
unsigned char *auth_get_entry(unsigned int idx)
{
    unsigned char *base;
    if (idx > 31U)
        return 0;
    base = (g_auth.use_dev && g_auth.dev_entries) ? g_auth.dev_entries : g_auth.prod_entries;
    return base + idx * 0x10eU;
}

/* return non-zero if dev auth table mode is active. */
int auth_is_dev_mode(void)
{
    return g_auth.use_dev;
}

/* toggle between prod and dev auth table mode. */
void auth_toggle_dev_mode(void)
{
    g_auth.use_dev = !g_auth.use_dev;
}

/* clear dev auth table mode flag. */
void auth_clear_dev_mode(void)
{
    g_auth.use_dev = 0;
}

/* select the dev auth table. */
void auth_set_dev_mode(void)
{
    g_auth.use_dev = 1;
}

/* toggle which root table pair (prod or dev) is selected. */
void auth_toggle_table_mode(void)
{
    g_auth.mode = !g_auth.mode;
}

/* return byte size of one auth table entry (0x10E). */
int auth_entry_size(void)
{
    return 0x10e;
}

/* register development auth root table pointer. */
void init_auth_tables(void)
{
    auth_set_dev_tables((void *)0x0001FC70u, 0);
}
