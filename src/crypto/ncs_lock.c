/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* OpenSSL locking callbacks on Nucleus semaphores. */

#include "ncs.h"
#include "libc.h"
#include "nu_internal.h"
#include "nucleus/nucleus.h"

void *g_ncs_locks[10] = { 0 };

/* delete the lock semaphores created by ncs_init_locks. */
void ncs_free_locks(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (g_ncs_locks[i]) {
            nu_delete_sem_and_free(g_ncs_locks[i]);
            g_ncs_locks[i] = 0;
        }
    }
}

/* lazily allocate 10 lock handles in g_ncs_locks. */
void ncs_init_locks(void)
{
    unsigned int i;
    for (i = 0u; i < 10u; i++) {
        if (g_ncs_locks[i] == 0)
            g_ncs_locks[i] = Ncs_Create_Ssl_Sem(1u);
    }
}

/* lock/unlock NCS mutex slot type (mode & 1 locks, else unlocks). */
void CRYPTO_lock(int mode, int type)
{
    if (!g_ncs_locks[type])
        ncs_init_locks();
    if (mode & 1)
        nu_obtain_sem(g_ncs_locks[type], -1);
    else
        nu_release_sem(g_ncs_locks[type]);
}

/* locked integer increment via CRYPTO_lock callback. */
int CRYPTO_add_lock(int *ptr, int delta, int type)
{
    int ret;
    CRYPTO_lock(9, type);
    *ptr += delta;
    ret = *ptr;
    CRYPTO_lock(10, type);
    return ret;
}

/* create the locks when reason is 1 or 3. */
int ncs_locks_attach(int reason)
{
    if (reason == 1 || reason == 3)
        ncs_init_locks();
    return 1;
}

/* keep the source line of the last error. */
void ERR_put_error(int lib, int func, int reason, const char *file, unsigned int line)
{
    (void)lib;
    (void)func;
    (void)reason;
    (void)file;
    g_ncs_last_error = line;
}

/* the current task identifies the thread (OpenSSL CRYPTO_thread_id). */
void *CRYPTO_thread_id(void)
{
    return TCC_Current_Task_Pointer();
}

int nu_release_sem(void *p)
{
    return SMC_Release_Semaphore(p) ? -1 : 0;
}

int nu_obtain_sem(void *p, int val)
{
    int r = SMC_Obtain_Semaphore(p, (unsigned int)val);
    if (r == 0) return 0;
    if (r == -50) return 1;
    return -1;
}

int nu_delete_sem_and_free(void *p)
{
    int r = SMC_Delete_Semaphore(p);
    if (r != 0)
        return -1;
    ncs_crypto_free(p);
    return 0;
}

/* allocate and create an "SSL" semaphore with initial count. */
void *Ncs_Create_Ssl_Sem(unsigned int init_count)
{
    unsigned char *sem = ncs_crypto_malloc(40u);
    void *ret = 0;

    if (sem) {
        memset(sem, 0, 40u);
        if (SMC_Create_Semaphore(sem, "SSL", init_count, 6) == 0)
            ret = sem;
    }
    return ret;
}
