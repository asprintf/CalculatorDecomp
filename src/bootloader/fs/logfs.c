/* CFLAGS: -Os -fstack-protector */
/* LOGFS: a file system for logs on NAND, see logfs.h. */

#include "logfs.h"
#include "fs_path.h"
#include "libc.h"
#include "nucleus.h"
#include "pool_table.h"
#include "str_funcs.h"
#include "time.h"
#include "uart.h"

#define LOGFS_BUFFER 2048
#define PARTIAL_FULL 0x80       /* first byte of a page on which all other bytes are used. Else there is a length. */

enum { OPEN_WRITE = 3, OPEN_CREATE = 0x100, OPEN_TRUNCATE = 0x200 };

static void *g_logfs_pool;

int logfs_is_erased(const unsigned char *data, unsigned int len)
{
    unsigned int i;

    for (i = 0; i < len; i++) {
        if (data[i] != 0xFF)
            break;
    }
    return i == len;
}

int logfs_unregister(void)
{
    int ret = NU_Unregister_File_System("LOGFS");

    if (ret == 0)
        open_files_free_all();
    return ret;
}

int logfs_register(void)
{
    struct FileSystemOps ops;

    ops.format = logfs_format;
    ops.get_format_info = logfs_get_format_info;
    ops.init = logfs_init;
    ops.mount = logfs_mount;
    ops.unmount = logfs_unmount;
    ops.disk_abort = logfs_disk_abort;
    ops.freespace = logfs_freespace;
    ops.flush = logfs_flush;
    ops.open = logfs_open;
    ops.close = logfs_close;
    ops.seek = logfs_seek;
    ops.read = logfs_read;
    ops.write = logfs_write;
    ops.utime = logfs_utime;
    ops.set_attributes = logfs_set_attributes;
    ops.get_attributes = logfs_get_attributes;
    ops.truncate = logfs_truncate;
    ops.remove = logfs_delete;
    ops.rename = logfs_rename;
    ops.find_first = logfs_find_first;
    ops.find_next = logfs_find_next;
    ops.find_done = logfs_find_done;
    ops.make_dir = logfs_make_dir;
    ops.remove_dir = logfs_remove_dir;
    ops.get_current_dir = logfs_get_current_dir;
    ops.make_current_dir = logfs_make_current_dir;
    ops.free_current_dir = logfs_free_current_dir;
    ops.release = logfs_release;
    ops.reclaim = logfs_reclaim;
    return NU_Register_File_System("LOGFS", &ops);
}

void logfs_reclaim(unsigned short dev)
{
    console_printf("LOG FS: %s: dh: %d\n", "logfs_reclaim", dev);
}

void logfs_release(unsigned short dev)
{
    console_printf("LOG FS: %s: dh: %d\n", "logfs_release", dev);
}

int logfs_get_format_info(unsigned short dev)
{
    console_printf("LOG FS: %s: dh: %d\n", "logfs_get_format_info", dev);
    return 0;
}

int logfs_remove_dir(const char *path)
{
    console_printf("LOG FS: %s:%s\n", "logfs_remove_dir", path);
    return NUF_ACCES;
}

int logfs_make_dir(const char *path)
{
    console_printf("LOG FS: %s:%s\n", "logfs_make_dir", path);
    return NUF_ACCES;
}

int logfs_flush(int fd)
{
    console_printf("LOG FS: %s: fd:%d\n", "logfs_flush", fd);
    return NUF_ACCES;
}

int logfs_truncate(int fd, int offset)
{
    console_printf("LOG FS: %s: fd: %d\n", "logfs_truncate", fd);
    return NUF_ACCES;
}

int logfs_set_attributes(const char *path, unsigned char attributes)
{
    console_printf("LOG FS: %s\n", "logfs_set_attributes");
    return NUF_ACCES;
}

int logfs_utime(struct DirEntry *entry, unsigned short access_date, unsigned short access_time, unsigned short update_date,
                unsigned short update_time, unsigned short create_date, unsigned short create_time)
{
    console_printf("LOG FS: %s\n", "logfs_utime");
    return 0;
}

int logfs_disk_abort(unsigned short dev)
{
    console_printf("LOG FS: %s: dh: %d\n", "logfs_disk_abort", dev);
    return 0;
}

int logfs_get_current_dir(unsigned short dev, const char *dir, char *dst)
{
    char *current = 0;
    int ret = FILE_Mount_Get_Current_Dir(dev, &current);

    if (ret == 0 && current)
        strncpy(dst, current, strlen(current) + 1);
    else
        strncpy(dst, "\\", 2);
    return ret;
}

int logfs_free_current_dir(unsigned short dev, char *dir)
{
    return DMC_Deallocate_Memory(dir);
}

int logfs_find_done(struct DirEntry *entry)
{
    if (entry->search) {
        DMC_Deallocate_Memory(entry->search);
        entry->search = 0;
    }
    return 0;
}

void logfs_clear_file(struct LogfsFile *file, unsigned int index)
{
    file->index = index;
    file->created = 0;
    file->changed = 0;
    memset(file->name, 0, sizeof(file->name));
    memset(file->blocks, LOGFS_NO_BLOCK, sizeof(file->blocks));
    file->pages = 0;
    file->partial_page = 0;
    file->partial_len = 0;
    file->size = 0;
    file->bad = 0;
}

/* allocate the full name of a folder, with \ at the end. */
int logfs_make_current_dir(unsigned short dev, const char *path, char **dir)
{
    char *full, *current;
    int ret;

    if (strlen(path) > 255)
        return NUF_LONGPATH;
    if (path[1] == ':')
        path += 2;
    ret = DMC_Allocate_Memory(g_logfs_pool, (void **)&full, 256, 0);
    if (ret)
        return ret;
    memset(full, 0, 256);
    if (*path == '\\') {
        strncpy(full, path, 256);
    } else {
        ret = FILE_Mount_Get_Current_Dir(dev, &current);
        if (ret == 0)
            strncpy(full, current, 256);
        strncat(full, path, 256 - strlen(full));
    }
    if (full[strlen(full) - 1] != '\\')
        strncat(full, "\\", 256 - strlen(full));
    *dir = full;
    return ret;
}

/* a cluster is a block. */
int logfs_freespace(unsigned short dev, unsigned char *cluster_sectors, unsigned short *sector_size,
                    unsigned int *free_clusters, unsigned int *clusters)
{
    struct LogfsMount *mount = 0;
    unsigned int i, used = 0;
    int ret;

    ret = FILE_Mount_Get_Data(dev, &mount);
    if (!mount)
        return NUF_NOT_OPENED;
    *clusters = mount->blocks;
    *cluster_sectors = mount->block_pages;
    *sector_size = mount->page_size;
    for (i = 0; i < LOGFS_BLOCKS; i++) {
        if (mount->used[i])
            used++;
    }
    *free_clusters = mount->blocks - used;
    return ret;
}

int logfs_format(unsigned short dev, const void *params)
{
    struct FileDevInfo info;
    int ret;

    ret = FILE_Dev_Ioctl(dev, FILE_DEV_GET_INFO, &info);
    if (ret)
        return ret;
    if (LOGFS_BUFFER % info.sector_size)
        return FS_ERR_FORMAT;
    return FILE_Dev_Ioctl(dev, FILE_DEV_ERASE, &info);
}

int logfs_free_block(struct LogfsMount *mount, unsigned int index, unsigned int part)
{
    struct LogfsBlock *b = (struct LogfsBlock *)mount->buffer;
    int ret;

    b->block = mount->files[index].blocks[part];
    ret = FILE_Dev_Ioctl(mount->dev, FILE_DEV_FREE_BLOCK, b);
    if (ret)
        return ret;
    mount->files[index].blocks[part] = LOGFS_NO_BLOCK;
    mount->used[b->block] = 0;
    return ret;
}

int logfs_delete_file(struct LogfsMount *mount, unsigned int index)
{
    unsigned int i;

    for (i = 0; i < LOGFS_FILES; i++) {
        if (mount->files[index].blocks[i] != LOGFS_NO_BLOCK)
            logfs_free_block(mount, index, i);
    }
    logfs_clear_file(&mount->files[index], index);
    return 0;
}

/* free the blocks after a missing one. */
void logfs_check_file_continuity(struct LogfsMount *mount, struct LogfsFile *file)
{
    unsigned int i;
    int gap = 0;

    for (i = 0; i < LOGFS_PARTIAL; i++) {
        if (file->blocks[i] == LOGFS_NO_BLOCK) {
            gap = 1;
        } else if (gap) {
            console_printf("LOG FS: %s: Deallocate block (%s:%d)\n", "checkFileContinuity", file->name, i);
            logfs_free_block(mount, file->index, i);
        }
    }
}

/* find a name from file `index` on. */
unsigned int logfs_find_file(struct LogfsMount *mount, const char *pattern, unsigned int index)
{
    unsigned int ret = LOGFS_NO_FILE;

    for (; index < LOGFS_FILES; index++) {
        if (FILE_Name_Matches(mount->files[index].name, pattern)) {
            ret = index;
            break;
        }
    }
    return ret;
}

int logfs_find_next(struct DirEntry *entry)
{
    struct LogfsSearch *s = entry->search;
    char short_name[9], ext[4];
    int ret = NUF_NOFILE;

    for (; s->index < LOGFS_FILES; s->index++) {
        path_get_dir(s->mount->files[s->index].name, s->file_dir);
        path_get_name(s->mount->files[s->index].name, s->name);
        path_split_name(s->name, short_name, ext);
        if (strcmp(s->file_dir, s->dir) == 0 && FILE_Name_Matches(s->name, s->pattern)) {
            ret = 0;
            break;
        }
    }
    if (ret == 0) {
        entry->size = s->mount->files[s->index].size;
        strncpy(entry->name, s->name, sizeof(entry->name));
        FILE_Make_Short_Name(entry->short_name, entry->short_ext, short_name, ext);
        entry->attributes = 0;
        localtime(&s->mount->files[s->index].created);
        entry->created_time = 0;
        entry->created_date = 0;
        entry->created_hundredths = 0;
        s->index++;
    } else {
        DMC_Deallocate_Memory(entry->search);
        entry->search = 0;
    }
    return ret;
}

int logfs_find_first(struct DirEntry *entry, char *pattern)
{
    struct LogfsSearch *s = 0;
    char *dir = 0;
    struct LogfsMount *mount = 0;

    FILE_Mount_Get_Data(entry->dev, &mount);
    if (!mount)
        return NUF_NOT_OPENED;
    path_to_slashes(pattern);
    if (DMC_Allocate_Memory(g_logfs_pool, (void **)&s, sizeof(*s), 0))
        return NUF_NO_MEMORY;
    entry->search = s;
    s->mount = mount;
    if (FILE_Mount_Get_Current_Dir(entry->dev, &dir) == 0 && dir)
        path_join_slashes(dir, pattern, s->dir);
    else
        path_join_slashes("/", pattern, s->dir);
    path_get_name(s->dir, s->pattern);
    path_get_dir(s->dir, s->file_dir);
    strcpy(s->dir, s->file_dir + 1);
    s->index = 0;
    return logfs_find_next(entry);
}

int logfs_get_attributes(unsigned char *attributes, const char *path)
{
    char *dir = 0;
    struct LogfsMount *mount = 0;
    char full[256];
    char *name;
    struct FileMount *m;
    unsigned int i;
    int ret;

    m = FILE_Mount_Of_Path(path);
    if (!m || FILE_Dev_Check(m->dev) != 0)
        return FS_ERR_NOT_MOUNTED;
    if (FILE_Mount_Get_Data(m->dev, &mount) != 0 || !mount)
        return NUF_NOT_OPENED;
    ret = FILE_Mount_Get_Current_Dir(m->dev, &dir);
    if (ret == 0 && dir)
        path_join_slashes(dir, path, full);
    else
        path_join_slashes("/", path, full);
    name = full;
    if (*name == '/')
        name++;
    i = logfs_find_file(mount, name, 0);
    if (i == LOGFS_NO_FILE)
        return NUF_NOFILE;
    if (attributes)
        *attributes = mount->files[i].attributes;
    return ret;
}

int logfs_delete(const char *path)
{
    char *dir = 0;
    struct LogfsMount *mount = 0;
    char full[256];
    char *name;
    struct FileMount *m;
    unsigned int i;

    m = FILE_Mount_Of_Path(path);
    if (!m || FILE_Dev_Check(m->dev) != 0)
        return FS_ERR_NOT_MOUNTED;
    if (FILE_Mount_Get_Data(m->dev, &mount) != 0 || !mount)
        return NUF_NOT_OPENED;
    if (FILE_Mount_Get_Current_Dir(m->dev, &dir) == 0 && dir)
        path_join_slashes(dir, path, full);
    else
        path_join_slashes("/", path, full);
    name = full;
    if (*name == '/')
        name++;
    i = logfs_find_file(mount, name, 0);
    if (i == LOGFS_NO_FILE)
        return NUF_NOFILE;
    return logfs_delete_file(mount, i);
}

/* read `count` pages of a block from *page on, without those that cannot be read. *page becomes the next page, or 0 at
   the end of the block. Returns how many were read. */
unsigned int logfs_read_good_pages(struct LogfsMount *mount, unsigned int block, unsigned char *dst,
                                   unsigned int *page, unsigned int count)
{
    unsigned int i;
    unsigned int n = 0;

    for (i = *page; i < mount->block_pages; i++) {
        if (FILE_Dev_IO(mount->dev, block * mount->block_pages + i, dst, 1, 1) == 0) {
            n++;
            dst += mount->page_size;
            if (n == count) {
                i++;
                *page = i;
                break;
            }
        }
    }
    if (i == mount->block_pages)
        *page = 0;
    return n;
}

int logfs_write_block(struct LogfsMount *mount, unsigned int block, unsigned char *src, unsigned int pages)
{
    return FILE_Dev_IO(mount->dev, block * mount->block_pages, src, pages, 0);
}

/* read the bytes after the last whole page. Returns how many these are. */
unsigned int logfs_read_partial(struct LogfsMount *mount, struct LogfsFile *file, void *dst, unsigned int size)
{
    if (file->partial_len == 0 || file->partial_len > size)
        return 0;
    if (FILE_Dev_IO(mount->dev, file->blocks[LOGFS_PARTIAL] * mount->block_pages + file->partial_page, mount->buffer,
                    1, 1))
        return 0;
    memcpy(dst, mount->buffer + (file->partial_len == mount->page_size - 1 ? 1 : 2), file->partial_len);
    return file->partial_len;
}

/* returns the number of bytes. */
unsigned int logfs_read_file(struct LogfsMount *mount, struct LogfsFile *file, unsigned int page, unsigned char *dst,
                             unsigned int size)
{
    unsigned int part = page / mount->block_pages;
    unsigned int i = page % mount->block_pages;
    unsigned int pages = size / mount->page_size;
    unsigned int len = 0;
    int left = file->pages - page;
    unsigned int n;

    while (pages != 0 && left > 0) {
        if (i >= mount->block_pages) {
            part++;
            i = 0;
        }
        n = left < pages ? left : pages;
        n = n < mount->block_pages - i ? n : mount->block_pages - i;
        FILE_Dev_IO(mount->dev, file->blocks[part] * mount->block_pages + i, dst, n, 1);
        left -= n;
        dst += n * mount->page_size;
        pages -= n;
        i += n;
        len += n * mount->page_size;
    }
    if (left == 0)
        len += logfs_read_partial(mount, file, dst, size - len);
    return len;
}

/* find out which blocks are used by which file. */
int logfs_scan_file_system(struct LogfsMount *mount)
{
    struct LogfsBlock *b = (struct LogfsBlock *)mount->buffer;
    struct LogfsInfo *info = (struct LogfsInfo *)(mount->buffer + 8);
    unsigned int i;

    for (i = 0; i < mount->blocks; i++) {
        b->block = i;
        if (FILE_Dev_Ioctl(mount->dev, FILE_DEV_READ_HEADER, b))
            continue;
        /* Both messages print the address of b instead of its number. The numbers of a punished block are still used. */
        if (info->file > LOGFS_FILES || info->part > LOGFS_FILES) {
            console_printf("LOG FS: %s: Block %d was bad...so it was punished! (%d:%d)\n", "scanFileSystem", b,
                           info->file, info->part);
            FILE_Dev_Ioctl(mount->dev, FILE_DEV_FREE_BLOCK, b);
        }
        if (info->part == LOGFS_PARTIAL) {
            memcpy(mount->files[info->file].name, info->name, sizeof(info->name));
            mount->files[info->file].attributes = info->attributes;
        }
        if (mount->files[info->file].blocks[info->part] != LOGFS_NO_BLOCK) {
            mount->files[info->file].bad = 1;
            console_printf("LOG FS: %s: Block: %d File was bad...so it will be punished! (%s:%d)\n", "scanFileSystem",
                           b, mount->files[info->file].name, info->part);
        } else {
            mount->files[info->file].blocks[info->part] = i;
        }
        if (mount->files[info->file].created == 0)
            mount->files[info->file].created = info->time;
        if (info->time < mount->files[info->file].created)
            mount->files[info->file].created = info->time;
        if (info->time > mount->files[info->file].changed)
            mount->files[info->file].changed = info->time;
        mount->used[i] = 1;
    }
    return 0;
}

/* returns the number of the block. */
unsigned int logfs_alloc_block(struct LogfsMount *mount, unsigned int index, unsigned int part)
{
    struct LogfsBlock *b = (struct LogfsBlock *)mount->buffer;
    struct LogfsInfo *info = (struct LogfsInfo *)(mount->buffer + 8);
    unsigned int i;

    memset(info, 0, sizeof(*info));
    info->time = time(0);
    strncpy(info->name, mount->files[index].name, sizeof(info->name));
    info->attributes = mount->files[index].attributes;
    info->part = part;
    info->file = index;
    for (i = 0; i < LOGFS_BLOCKS; i++) {
        if (!mount->used[i])
            break;
    }
    b->block = i;
    if (FILE_Dev_Ioctl(mount->dev, FILE_DEV_ALLOC_BLOCK, b))
        return LOGFS_NO_BLOCK;
    mount->used[b->block] = 1;
    return b->block;
}

/* write the bytes after the last whole page. If there were none when LOGFS was mounted, partial_page is still the page that
   logfs_end_partial wrote: this writes over it, and the bytes are lost at the next mount. */
int logfs_write_partial(struct LogfsMount *mount, struct LogfsFile *file, const void *src, unsigned int len)
{
    unsigned short n = len;
    unsigned char *dst;

    if (file->partial_len) {
        file->partial_page++;
        if (file->partial_page >= mount->block_pages) {
            logfs_free_block(mount, file->index, LOGFS_PARTIAL);
            file->blocks[LOGFS_PARTIAL] = logfs_alloc_block(mount, file->index, LOGFS_PARTIAL);
            file->partial_page = 0;
        }
    }
    if (len < mount->page_size) {
        dst = mount->buffer;
        if (len == mount->page_size - 1) {
            *dst++ = PARTIAL_FULL;
        } else {
            mount->buffer[1] = ((unsigned char *)&n)[0];
            mount->buffer[0] = ((unsigned char *)&n)[1];
            dst += 2;
        }
        memcpy(dst, src, len);
        if (FILE_Dev_IO(mount->dev, file->blocks[LOGFS_PARTIAL] * mount->block_pages + file->partial_page,
                        mount->buffer, 1, 0) == 0)
            file->partial_len = len;
    }
    return 0;
}

/* move the bytes after the last whole page to a new block. */
int logfs_clean_partial(struct LogfsMount *mount, struct LogfsFile *file)
{
    void *buf = 0;
    int ret = 0;
    unsigned int len = 0;

    console_printf("LOG FS: %s: Clean File: %s!\n", "cleanPartial", file->name);
    if (file->partial_len) {
        ret = DMC_Allocate_Memory(g_logfs_pool, &buf, LOGFS_BUFFER, 0);
        if (ret == 0) {
            len = logfs_read_partial(mount, file, buf, mount->page_size);
            file->partial_len = 0;
            file->partial_page = 0;
        }
    }
    logfs_free_block(mount, file->index, LOGFS_PARTIAL);
    file->blocks[LOGFS_PARTIAL] = logfs_alloc_block(mount, file->index, LOGFS_PARTIAL);
    if (len)
        logfs_write_partial(mount, file, buf, len);
    if (buf)
        DMC_Deallocate_Memory(buf);
    return ret;
}

int logfs_rename(const char *path, const char *new_path)
{
    char *dir = 0;
    struct LogfsMount *mount = 0;
    char full[256];
    char *name;
    struct LogfsFile *file;
    struct FileMount *m;
    unsigned int i;

    m = FILE_Mount_Of_Path(path);
    if (!m || FILE_Dev_Check(m->dev) != 0)
        return FS_ERR_NOT_MOUNTED;
    if (FILE_Mount_Get_Data(m->dev, &mount) != 0 || !mount)
        return NUF_NOT_OPENED;
    if (FILE_Mount_Get_Current_Dir(m->dev, &dir) == 0 && dir)
        path_join_slashes(dir, path, full);
    else
        path_join_slashes("/", path, full);
    name = *full == '/' ? full + 1 : full;
    i = logfs_find_file(mount, name, 0);
    if (i == LOGFS_NO_FILE)
        return NUF_NOFILE;
    file = &mount->files[i];
    if (dir)
        path_join_slashes(dir, new_path, full);
    else
        path_join_slashes("/", new_path, full);
    name = *full == '/' ? full + 1 : full;
    strncpy(file->name, name, sizeof(file->name));
    return logfs_clean_partial(mount, file);
}

/* find the last page that was written to the block for the bytes after the whole pages. */
void logfs_scan_partial(struct LogfsMount *mount, struct LogfsFile *file)
{
    unsigned int i;
    int bad = 0;
    union {
        unsigned short len;
        unsigned char bytes[2];
    } u;

    for (i = 0; i < mount->block_pages; i++) {
        if (FILE_Dev_IO(mount->dev, file->blocks[LOGFS_PARTIAL] * mount->block_pages + i, mount->buffer, 1, 1)) {
            bad = 1;
            continue;
        }
        if (mount->buffer[0] == 0xFF)
            break;
        file->partial_page = i;
        if (mount->buffer[0] == PARTIAL_FULL) {
            file->partial_len = mount->page_size - 1;
        } else {
            u.bytes[0] = mount->buffer[1];
            u.bytes[1] = mount->buffer[0];
            file->partial_len = u.len;
        }
    }
    if (bad)
        logfs_clean_partial(mount, file);
}

/* These bytes are in a whole page now: write a page that says that there are none. */
int logfs_end_partial(struct LogfsMount *mount, struct LogfsFile *file)
{
    int ret = 0;

    if (file->partial_len) {
        memset(mount->buffer, 0, mount->page_size);
        file->partial_page++;
        if (file->partial_page + 1 >= mount->block_pages) {
            logfs_free_block(mount, file->index, LOGFS_PARTIAL);
            file->blocks[LOGFS_PARTIAL] = logfs_alloc_block(mount, file->index, LOGFS_PARTIAL);
            file->partial_page = 0;
            file->partial_len = 0;
        } else {
            ret = FILE_Dev_IO(mount->dev, file->blocks[LOGFS_PARTIAL] * mount->block_pages + file->partial_page,
                              mount->buffer, 1, 0);
            if (ret == 0) {
                file->partial_len = 0;
                file->partial_page++;
            }
        }
    }
    return ret;
}

/* add whole pages to a file. Returns the number of bytes. */
unsigned int logfs_write_pages(struct LogfsMount *mount, struct LogfsFile *file, unsigned int page,
                               unsigned char *src, unsigned int count)
{
    unsigned int part = page / mount->block_pages;
    unsigned int i = page % mount->block_pages;
    unsigned int room = mount->block_pages - file->pages % mount->block_pages;
    unsigned int len = 0;
    unsigned int n, block, size;
    int ret;

    while (count) {
        if (file->blocks[part] == LOGFS_NO_BLOCK) {
            block = logfs_alloc_block(mount, file->index, part);
            i = 0;
            if (block == LOGFS_NO_BLOCK)
                break;
            file->blocks[part] = block;
            room = mount->block_pages;
        }
        n = room < count ? room : count;
        ret = FILE_Dev_IO(mount->dev, file->blocks[part] * mount->block_pages + i, src, n, 0);
        room -= n;
        count -= n;
        part++;
        i = 0;
        if (ret)
            break;
        size = n * mount->page_size;
        file->pages += n;
        if (file->partial_len)
            logfs_end_partial(mount, file);
        len += size;
        src += size;
    }
    return len;
}

/* write the whole pages of the buffer. */
void logfs_write_buffer(struct LogfsMount *mount, struct OpenFile *f)
{
    unsigned char *src = f->write.data + f->write.start;
    unsigned int len;

    if (f->write.len >= mount->page_size) {
        len = logfs_write_pages(mount, f->file, f->write.page, src, f->write.len / mount->page_size);
        if (len) {
            f->write.page += len / mount->page_size;
            f->write.len -= len;
            if (f->write.len == 0)
                f->write.start = 0;
            else
                f->write.start += len;
        }
    }
}

/* move the pages from block `part` on to new blocks, without those that cannot be read. */
void logfs_clean_file(struct LogfsMount *mount, struct LogfsFile *file, unsigned int part)
{
    unsigned int page = 0;
    unsigned char *buf;
    unsigned int from;
    unsigned int to = part;
    unsigned int got = 0;
    unsigned int block, n;
    unsigned char *dst;

    console_printf("LOG FS: %s: Clean File: %s!\n", "cleanFile", file->name);
    DMC_Allocate_Memory(g_logfs_pool, (void **)&buf, mount->page_size * mount->block_pages, 0);
    for (from = part; from < LOGFS_FILES; from++) {
        if (from == LOGFS_PARTIAL)
            continue;
        if (file->blocks[from] >= mount->blocks)
            break;
        page = 0;
        do {
            if (got != mount->block_pages) {
                block = file->blocks[from];
                dst = buf + got * mount->page_size;
                n = mount->block_pages - got;
                console_printf("LOG FS: %s: Read %d Pages (%s:%d)\n", "cleanFile", n, file->name, from);
                got += logfs_read_good_pages(mount, block, dst, &page, n);
                if (page == 0) {
                    console_printf("LOG FS: %s: Deallocate block (%s:%d)\n", "cleanFile", file->name, from);
                    logfs_free_block(mount, file->index, from);
                }
            }
            if (got == mount->block_pages) {
                block = file->blocks[to];
                if (block == LOGFS_NO_BLOCK) {
                    console_printf("LOG FS: %s: Allocate block (%s:%d)\n", "cleanFile", file->name, to);
                    block = logfs_alloc_block(mount, file->index, to);
                    if (block != LOGFS_NO_BLOCK)
                        file->blocks[to] = block;
                }
                logfs_write_block(mount, block, buf, got);
                to++;
                got = 0;
            }
        } while (page);
    }
    if (got) {
        block = file->blocks[to];
        if (block == LOGFS_NO_BLOCK) {
            block = logfs_alloc_block(mount, file->index, to);
            if (block != LOGFS_NO_BLOCK)
                file->blocks[to] = block;
        }
        logfs_write_block(mount, block, buf, got);
    }
    if (buf)
        DMC_Deallocate_Memory(buf);
}

/* whole pages of a file. If some cannot be read, the file is cleaned. */
unsigned int logfs_count_pages(struct LogfsMount *mount, struct LogfsFile *file)
{
    unsigned int page;
    unsigned int block;
    unsigned int i;
    unsigned int bad = LOGFS_NO_BLOCK;
    unsigned int count = 0;

    for (i = 0; i < LOGFS_FILES; i++) {
        if (i == LOGFS_PARTIAL)
            continue;
        block = file->blocks[i];
        if (block >= mount->blocks)
            break;
        for (page = 0; page < mount->block_pages; page++) {
            if (FILE_Dev_IO(mount->dev, block * mount->block_pages + page, mount->buffer, 1, 1) == 0) {
                if (logfs_is_erased(mount->buffer, mount->page_size))
                    break;
                count++;
            } else if (bad == LOGFS_NO_BLOCK) {
                bad = i;
            }
        }
    }
    if (bad != LOGFS_NO_BLOCK)
        logfs_clean_file(mount, file, bad);
    return count;
}

/* find out how long a file is, or delete it if something is wrong with it. */
int logfs_check_file(struct LogfsMount *mount, unsigned int index)
{
    if (!mount->files[index].bad) {
        if (mount->files[index].name[0]) {
            logfs_check_file_continuity(mount, &mount->files[index]);
            mount->files[index].pages = logfs_count_pages(mount, &mount->files[index]);
            mount->files[index].size = mount->files[index].pages * mount->page_size;
            logfs_scan_partial(mount, &mount->files[index]);
            mount->files[index].size += mount->files[index].partial_len;
        } else {
            logfs_delete_file(mount, mount->files[index].index);
        }
    } else {
        logfs_delete_file(mount, mount->files[index].index);
    }
    return 0;
}

/* returns the number of the file. */
unsigned int logfs_create_file(struct LogfsMount *mount, const char *name)
{
    unsigned int i, block;
    unsigned int ret = LOGFS_NO_FILE;

    for (i = 0; i < LOGFS_FILES; i++) {
        if (mount->files[i].blocks[0] == LOGFS_NO_BLOCK)
            break;
    }
    if (i < LOGFS_FILES) {
        logfs_clear_file(&mount->files[i], i);
        mount->files[i].created = time(0);
        strncpy(mount->files[i].name, name, sizeof(mount->files[i].name));
        block = logfs_alloc_block(mount, i, 0);
        if (block != LOGFS_NO_BLOCK) {
            mount->files[i].blocks[0] = block;
            block = logfs_alloc_block(mount, i, LOGFS_PARTIAL);
            if (block != LOGFS_NO_BLOCK) {
                mount->files[i].blocks[LOGFS_PARTIAL] = block;
                ret = i;
            }
        }
        if (ret == LOGFS_NO_FILE)
            logfs_delete_file(mount, i);
    }
    return ret;
}

/* always writes at the end of the file. */
unsigned int logfs_write(int fd, const void *src, unsigned int len)
{
    struct OpenFile *f = open_file_get(fd);
    struct LogfsMount *mount;
    const unsigned char *p = src;
    unsigned int done = 0;
    int room, n;
    unsigned char *dst;

    if (!f)
        return 0;
    mount = 0;
    FILE_Mount_Get_Data(f->dev, &mount);
    if (!mount)
        return 0;
    while (len) {
        room = f->write.size - f->write.len - f->write.start;
        if (room > 0) {
            n = (int)len < room ? len : room;
            dst = f->write.data;
            dst += f->write.start;
            memcpy(dst + f->write.len, p, n);
            f->write.len += n;
            f->size += n;
            f->pos = f->size;
            ((struct LogfsFile *)f->file)->size = f->size;
            len -= n;
            p += n;
            done += n;
        }
        logfs_write_buffer(mount, f);
        if (f->write.len + f->write.start >= f->write.size)
            break;
    }
    return done;
}

/* After a seek back to before the buffer this reads from the wrong place. */
unsigned int logfs_read(int fd, void *dst, unsigned int len)
{
    struct OpenFile *f = open_file_get(fd);
    struct LogfsMount *mount;
    unsigned char *p = dst;
    int left = len;
    unsigned int done = 0;
    unsigned int skip, n;

    if (!f)
        return 0;
    mount = 0;
    FILE_Mount_Get_Data(f->dev, &mount);
    if (!mount)
        return 0;
    while (left > 0) {
        if (f->read.start + f->read.len <= f->pos || f->read.len == 0) {
            f->read.page = f->pos / mount->page_size;
            f->read.start = f->read.page * mount->page_size;
            f->read.len = logfs_read_file(mount, f->file, f->read.page, f->read.data, f->read.size);
        }
        skip = f->pos - f->read.start;
        n = f->read.len - skip;
        n = left < n ? left : n;
        memcpy(p, f->read.data + skip, n);
        f->pos += n;
        p += n;
        left -= n;
        done += n;
        if (f->read.len < f->read.size)
            break;
    }
    return done;
}

int logfs_close(int fd)
{
    struct OpenFile *f = open_file_get(fd);
    struct LogfsMount *mount = 0;
    struct LogfsFile *file = f->file;
    unsigned char *src;
    int ret = 0;

    if (f->write.len) {
        ret = FILE_Mount_Get_Data(f->dev, &mount);
        if (mount) {
            logfs_write_buffer(mount, f);
            src = f->write.data + f->write.start;
            if (f->write.len) {
                logfs_write_partial(mount, f->file, src, f->write.len);
                f->write.start = 0;
                f->write.len = 0;
            }
        }
    }
    file->size = f->size;
    open_file_free(fd);
    return ret;
}

int logfs_seek(int fd, int offset, int whence)
{
    return open_file_seek_number(fd, offset, whence);
}

/* returns the number of the open file. */
int logfs_open(unsigned short dev, char *path, unsigned int flags, int mode)
{
    char *dir = 0;
    struct LogfsMount *mount = 0;
    char full[256];
    char *name;
    struct OpenFile *f;
    unsigned int i;
    int fd;

    FILE_Mount_Get_Data(dev, &mount);
    if (!mount)
        return NUF_NOT_OPENED;
    if (FILE_Mount_Get_Current_Dir(dev, &dir) == 0 && dir)
        path_join_slashes(dir, path, full);
    else
        path_join_slashes("/", path, full);
    name = full;
    if (*name == '/')
        name++;
    i = logfs_find_file(mount, name, 0);
    if (i == LOGFS_NO_FILE) {
        if (flags & OPEN_CREATE)
            i = logfs_create_file(mount, name);
    } else if (flags & OPEN_TRUNCATE) {
        if (logfs_delete_file(mount, i) == 0)
            i = logfs_create_file(mount, name);
        else
            i = LOGFS_NO_FILE;
    }
    if (i != LOGFS_NO_FILE) {
        fd = open_file_add(dev, &mount->files[i], mount->files[i].size);
        if (fd == NUF_NO_MEMORY || open_file_alloc_buffers(fd) == NUF_NO_MEMORY)
            goto no_memory;
        f = open_file_get(fd);
        if (f) {
            if (flags & OPEN_WRITE) {
                f->write.len = logfs_read_partial(mount, &mount->files[i], f->write.data, f->write.size);
                f->write.page = mount->files[i].size / mount->page_size;
                f->write.size = f->write.size / mount->page_size * mount->page_size;
            }
            f->read.size = f->write.size / mount->page_size * mount->page_size;
        }
    } else {
        fd = NUF_NOFILE;
    }
done:
    return fd;
no_memory:
    open_file_free(fd);
    fd = NUF_NO_MEMORY;
    goto done;
}

int logfs_unmount(unsigned short dev)
{
    struct LogfsMount *mount = 0;
    int ret = FILE_Mount_Get_Data(dev, &mount);

    if (!mount)
        return FS_ERR_NOT_MOUNTED;
    if (mount->buffer) {
        DMC_Deallocate_Memory(mount->buffer);
        mount->buffer = 0;
    }
    mount->mounted = 0;
    mount->dev = 0;
    DMC_Deallocate_Memory(mount);
    FILE_Mount_Set_Data(dev, 0);
    return ret;
}

int logfs_mount(unsigned short dev, const void *params)
{
    struct FileDevInfo info;
    struct LogfsMount *mount = 0;
    unsigned int i, count, page_size;
    int ret;

    ret = FILE_Dev_Ioctl(dev, FILE_DEV_GET_INFO, &info);
    if (ret)
        goto fail;
    ret = DMC_Allocate_Memory(g_logfs_pool, (void **)&mount, sizeof(*mount), 0);
    if (ret)
        goto fail;
    memset(mount, 0, sizeof(*mount));
    mount->page_size = info.sector_size;
    mount->buffer = 0;
    mount->dev = dev;
    mount->mounted = 0;
    mount->block_pages = info.block_sectors;
    for (i = 0; i < LOGFS_FILES; i++)
        logfs_clear_file(&mount->files[i], i);
    ret = DMC_Allocate_Memory(g_logfs_pool, (void **)&mount->buffer, LOGFS_BUFFER, 0);
    if (ret)
        goto fail;
    page_size = mount->page_size;
    if (page_size > LOGFS_BUFFER) {
        ret = FS_ERR_SECTOR_SIZE;
        goto fail;
    }
    mount->blocks = info.sectors / info.block_sectors;
    count = sizeof(struct LogfsBlock) / page_size + 1;
    if (count * mount->page_size > LOGFS_BUFFER) {
        ret = FS_ERR_SECTOR_SIZE;
        goto fail;
    }
    ret = logfs_scan_file_system(mount);
    if (ret)
        goto fail;
    for (i = 0; i < LOGFS_FILES; i++) {
        ret = logfs_check_file(mount, i);
        if (ret)
            goto fail;
    }
    mount->mounted = 1;
    FILE_Mount_Set_Data(dev, mount);
    return ret;
fail:
    if (mount) {
        if (mount->buffer) {
            DMC_Deallocate_Memory(mount->buffer);
            mount->buffer = 0;
        }
        DMC_Deallocate_Memory(mount);
    }
    return ret;
}

int logfs_init(void)
{
    g_logfs_pool = pool_table_get(37, 0);
    return open_files_init();
}
