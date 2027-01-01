#ifndef POOL_TABLE_H
#define POOL_TABLE_H

/* Memory pool table: which pool each driver allocates from. */

/* Number of entries, one per driver ID. */
#ifdef BOOTLOADER
#define POOL_COUNT 41
#else
#define POOL_COUNT 38
#endif

extern unsigned int g_sysmem_pool;     /* system memory pool */

void pool_table_set_default(unsigned int idx, void *pool);
void pool_table_set(unsigned int idx, void *pool);
void *pool_table_get(unsigned int idx, unsigned int fallback);
void *pool_table_get_default(unsigned int idx);

#endif /* POOL_TABLE_H */
