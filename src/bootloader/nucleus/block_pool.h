#ifndef BLOCK_POOL_H
#define BLOCK_POOL_H

/* Pool of blocks of one size, a TI addition to Nucleus. */

int DMC_Create_Block_Pool(void *pool_p, const char *name, void *mem_p, unsigned int size, unsigned int block_size, unsigned char suspend_type);

#endif /* BLOCK_POOL_H */
