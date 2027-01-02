/* CFLAGS: -Os -fstack-protector */
/* Files that are open in ZIPFS and LOGFS. */

#include "open_files.h"
#include "file_device.h"
#include "nucleus.h"
#include "pool_table.h"

#define BUFFER_MIN 0x800
#define BUFFER_MAX 0x20000

enum { SEEK_FROM_START, SEEK_FROM_HERE, SEEK_FROM_END };

static unsigned int g_read_buffer_size = 0x8000;
static unsigned int g_write_buffer_size = 0x8000;
static int g_open_files_ready;
static struct OpenFile *g_open_files[OPEN_FILES_MAX];

int open_file_number_ok(unsigned int fd)
{
    return fd < OPEN_FILES_MAX;
}

int open_files_init(void)
{
    int i;

    if (!g_open_files_ready) {
        for (i = 0; i < OPEN_FILES_MAX; i++)
            g_open_files[i] = 0;
        g_open_files_ready = 1;
    }
    return 0;
}

/* sizes outside of 2 KB to 128 KB are ignored. */
void open_files_set_buffer_sizes(unsigned int read_size, unsigned int write_size)
{
    if (read_size >= BUFFER_MIN && read_size <= BUFFER_MAX)
        g_read_buffer_size = read_size;
    if (write_size >= BUFFER_MIN && write_size <= BUFFER_MAX)
        g_write_buffer_size = write_size;
}

struct OpenFile *open_file_get(unsigned int fd)
{
    if (!open_file_number_ok(fd))
        return 0;
    return g_open_files[fd];
}

/* returns the new position, or -1. */
unsigned int open_file_seek_number(unsigned int fd, int offset, int whence)
{
    struct OpenFile *f = open_file_get(fd);
    int pos;
    unsigned int size;
    int to;

    if (!f)
        return -1;
    pos = f->pos;
    size = f->size;
    switch (whence) {
    case SEEK_FROM_START:
        to = offset;
        break;
    case SEEK_FROM_HERE:
        to = offset + pos;
        break;
    case SEEK_FROM_END:
        to = offset + size;
        break;
    default:
        return -1;
    }
    if (to > (int)size || to < 0)
        return -1;
    f->pos = to;
    return to;
}

void open_file_free(unsigned int fd)
{
    if (open_file_number_ok(fd) && g_open_files[fd]) {
        if (g_open_files[fd]->read.data) {
            DMC_Deallocate_Memory(g_open_files[fd]->read.data);
            g_open_files[fd]->read.data = 0;
        }
        if (g_open_files[fd]->write.data) {
            DMC_Deallocate_Memory(g_open_files[fd]->write.data);
            g_open_files[fd]->write.data = 0;
        }
        DMC_Deallocate_Memory(g_open_files[fd]);
        g_open_files[fd] = 0;
    }
}

void open_files_free_all(void)
{
    int i;

    if (g_open_files_ready) {
        for (i = 0; i < OPEN_FILES_MAX; i++)
            open_file_free(i);
    }
}

int open_file_alloc_buffers(unsigned int fd)
{
    void *pool = pool_table_get(35, 0);
    struct OpenFile *f = open_file_get(fd);
    void *data;
    int ret;

    if (!f)
        return NUF_NO_MEMORY;
    data = 0;
    ret = DMC_Allocate_Memory(pool, &data, g_read_buffer_size, 0);
    if (ret)
        return ret;
    f->read.len = 0;
    f->read.start = 0;
    f->read.data = data;
    f->read.size = g_read_buffer_size;
    ret = DMC_Allocate_Memory(pool, &data, g_write_buffer_size, 0);
    if (ret)
        return ret;
    f->write.len = 0;
    f->write.start = 0;
    f->write.data = data;
    f->write.size = g_write_buffer_size;
    return ret;
}

/* returns the number of the new file. */
int open_file_add(unsigned short dev, void *file, unsigned int size)
{
    void *pool = pool_table_get(35, 0);
    struct OpenFile *f;
    int i, ret;

    for (i = 0; i < OPEN_FILES_MAX; i++) {
        if (!g_open_files[i])
            goto found;
    }
    return NUF_NO_MEMORY;
found:
    ret = DMC_Allocate_Memory(pool, (void **)&f, sizeof(*f), 0);
    if (ret)
        return ret;
    f->dev = dev;
    f->file = file;
    f->pos = 0;
    f->size = size;
    f->read.data = 0;
    f->write.data = 0;
    g_open_files[i] = f;
    return i;
}
