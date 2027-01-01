/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Memory pool table: which pool each driver allocates from. */

#include "pool_table.h"

struct PoolTable {
    void *defaults[2];     /* +0x00..0x07 */
    void *pools[38];       /* +0x08..0x9F */
};

extern struct PoolTable g_pool_table;

/* set default pool 0 or 1. */
void pool_table_set_default(unsigned int idx, void *pool)
{
    if (idx <= 1U)
        g_pool_table.defaults[idx] = pool;
}

/* return default pool 0 or 1. */
void *pool_table_get_default(unsigned int idx)
{
    if (idx > 1U)
        return 0;
    return g_pool_table.defaults[idx];
}

/* set the pool of entry idx (0..37). */
void pool_table_set(unsigned int idx, void *pool)
{
    if (idx <= 37U)
        (*(struct PoolTable *)((unsigned char *)&g_pool_table + idx * 4U)).pools[0] = pool;
}

/* return the pool of entry idx, or default pool `fallback` if it has none. */
void *pool_table_get(unsigned int idx, unsigned int fallback)
{
    void *pool = 0;

    if (idx <= 37U)
        pool = (*(struct PoolTable *)((unsigned char *)&g_pool_table + idx * 4U)).pools[0];
    if (pool == 0 && fallback <= 1U)
        pool = g_pool_table.defaults[fallback];
    return pool;
}
