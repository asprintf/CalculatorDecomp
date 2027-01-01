#ifndef POOL_TABLE_H
#define POOL_TABLE_H

/* Memory pool table: which pool each driver allocates from. */

extern unsigned int g_sysmem_pool;     /* system memory pool */

void pool_table_set_default(unsigned int idx, unsigned int pool);
void pool_table_set(unsigned int idx, unsigned int pool);
unsigned int pool_table_get(unsigned int idx, unsigned int fallback);

#endif /* POOL_TABLE_H */
