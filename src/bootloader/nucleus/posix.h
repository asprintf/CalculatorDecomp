#ifndef POSIX_H
#define POSIX_H

/* POSIX layer of Nucleus: threads on top of tasks. */

#define EINVAL             22

/* What the file functions leave in p_errno, which get_errno_addr() gives the address of. */
#define PENOENT            2        /* no such file or folder */
#define PEBADF             9        /* not an open file */
#define PEACCES            13       /* not allowed, for example writing a read-only file */
#define PEEXIST            17       /* file exists */
#define PEINVAL            22       /* bad parameter */
#define PEMFILE            24       /* too many open files */
#define PENOSPC            28       /* disk is full */

typedef unsigned int pthread_t;

struct sched_param {
    int sched_priority;             /* 255 is the highest, a task has 255 - sched_priority */
};

typedef struct {
    void *stack;                    /* +0x00: 0 = allocate one */
    unsigned int time_slice;        /* +0x04: in ns */
    unsigned int stack_size;        /* +0x08 */
    unsigned int valid;             /* +0x0C */
    unsigned int inherit_sched;     /* +0x10 */
    unsigned int word_14;           /* +0x14 */
    unsigned int priority;          /* +0x18 */
    unsigned int word_1c;           /* +0x1C */
    unsigned int word_20;           /* +0x20 */
} pthread_attr_t;

/* What the POSIX layer knows about a task. */
struct PosixTask {
    unsigned int id;                /* +0x000 */
    unsigned char pad_004[804];     /* +0x004 */
    int error;                      /* +0x328: its errno */
};

extern struct PosixTask g_posix_tasks[];
extern int g_no_task_errno;

int uprintf(const char *fmt, ...);
int posix_init(void);
int posix_ptr_valid(const void *p, unsigned int arg);
int posix_task_index(void *task);
int *get_errno_addr(void);
int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_setstacksize(pthread_attr_t *attr, unsigned int size);
int pthread_attr_setstackaddr(pthread_attr_t *attr, void *stack);
int pthread_attr_setinheritsched(pthread_attr_t *attr, unsigned int inherit);
int pthread_attr_setschedparam(pthread_attr_t *attr, const struct sched_param *param);
int pthread_create(pthread_t *thread, const pthread_attr_t *attr, void *(*entry)(void *), void *arg);

/* C library files */
struct File;

struct File *fopen(const char *path, const char *mode);
int fclose(struct File *f);
unsigned int fread(void *dst, unsigned int size, unsigned int count, struct File *f);
int fseek(struct File *f, int offset, int whence);

struct stat {
    unsigned int words_00[5];
    unsigned int st_size;           /* +0x14 */
    unsigned int words_18[4];
};

int stat(const char *path, struct stat *st);

#endif /* POSIX_H */
