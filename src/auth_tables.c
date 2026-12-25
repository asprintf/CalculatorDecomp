/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Authentication table slot selection (0x00001000..0x000010FC, 0x00001130). */

struct AuthTables {
    int use_dev;
    int mode;
    void *prod_root;
    void *dev_root;
    unsigned char *prod_entries;
    unsigned char *dev_entries;
};

extern struct AuthTables g_auth;

void auth_set_prod_tables(void *root, void *entries)
{
    if (root)
        g_auth.prod_root = root;
    g_auth.mode = 0;
    if (entries)
        g_auth.dev_root = entries;
}

void auth_set_dev_tables(void *root, void *entries)
{
    if (root)
        g_auth.prod_entries = root;
    g_auth.mode = 1;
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

unsigned char *auth_get_entry(unsigned int idx)
{
    if (idx > 31U)
        return 0;
    if (g_auth.use_dev && g_auth.dev_entries)
        return g_auth.dev_entries + idx * 0x10eU;
    return g_auth.prod_entries + idx * 0x10eU;
}

int auth_is_dev_mode(void)
{
    return g_auth.use_dev;
}

void auth_toggle_dev_mode(void)
{
    g_auth.use_dev = !g_auth.use_dev;
}

void auth_clear_dev_mode(void)
{
    g_auth.use_dev = 0;
}

int auth_entry_size(void)
{
    return 0x10e;
}
