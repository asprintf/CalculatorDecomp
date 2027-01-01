/* CFLAGS: -Os */
/* Authentication table slot selection (0x00001000..0x000010FC, 0x00001130). */

#include "drv.h"
struct AuthTables {
    int use_dev;
    int mode;
    void *prod_root;
    void *dev_root;
    unsigned char *prod_entries;
    unsigned char *dev_entries;
};

extern struct AuthTables g_auth;

/* 0x00001000: select prod mode and set prod/dev root table pointers. */
void auth_set_prod_tables(void *root, void *entries)
{
    g_auth.mode = 0;
    if (root)
        g_auth.prod_root = root;
    if (entries)
        g_auth.dev_root = entries;
}

/* 0x00001028: select dev mode and set prod/dev entry table pointers. */
void auth_set_dev_tables(void *root, void *entries)
{
    g_auth.mode = 1;
    if (root)
        g_auth.prod_entries = root;
    if (entries)
        g_auth.dev_entries = entries;
}


/* 0x0000107C: return pointer to auth entry idx (0..31), stride 0x10E bytes. */
unsigned char *auth_get_entry(unsigned int idx)
{
    unsigned char *base;
    if (idx > 31U)
        return 0;
    base = (g_auth.use_dev && g_auth.dev_entries) ? g_auth.dev_entries : g_auth.prod_entries;
    return base + idx * 0x10eU;
}

/* 0x000010C0: return non-zero if dev auth table mode is active. */
int auth_is_dev_mode(void)
{
    return g_auth.use_dev;
}

/* 0x000010D0: toggle between prod and dev auth table mode. */
void auth_toggle_dev_mode(void)
{
    g_auth.use_dev = !g_auth.use_dev;
}

/* 0x000010EC: clear dev auth table mode flag. */
void auth_clear_dev_mode(void)
{
    g_auth.use_dev = 0;
}

/* 0x00001130: return byte size of one auth table entry (0x10E). */
int auth_entry_size(void)
{
    return 0x10e;
}

/* 0x00001100: select the dev auth table. */
void auth_set_dev_mode(void)
{
    g_auth.use_dev = 1;
}

/* 0x00001114: toggle which root table pair (prod or dev) is selected. */
void auth_toggle_table_mode(void)
{
    g_auth.mode = !g_auth.mode;
}
