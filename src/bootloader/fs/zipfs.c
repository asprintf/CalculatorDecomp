/* CFLAGS: -Os -fstack-protector */
/* ZIPFS: a zip on a device as a read-only file system. The device starts with a small header, the zip follows. */

#include "zipfs.h"
#include "fs_path.h"
#include "libc.h"
#include "nucleus.h"
#include "pool_table.h"
#include "posix.h"
#include "str_funcs.h"
#include "uart.h"

#define ZIPFS_BUFFER 2048
#define ZIP_ITSELF "/../basezipfile.zip"    /* name under which the whole zip can be read */

enum { SEEK_FROM_START, SEEK_FROM_HERE, SEEK_FROM_END };

static void *g_zipfs_pool;

unsigned int zipfs_round_down(const struct ZipfsMount *mount, unsigned int pos)
{
    return pos & -mount->sector_size;
}

/* seek in the zip itself. */
unsigned int zipfs_seek_raw(struct OpenFile *f, int offset, int whence)
{
    int pos = f->pos;
    unsigned int size = f->size;
    int to;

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

int zipfs_unregister(void)
{
    int ret = NU_Unregister_File_System("ZIPFS");

    if (ret == 0)
        open_files_free_all();
    return ret;
}

int zipfs_register(void)
{
    struct FileSystemOps ops;

    ops.format = zipfs_format;
    ops.get_format_info = zipfs_get_format_info;
    ops.init = zipfs_init;
    ops.mount = zipfs_mount;
    ops.unmount = zipfs_unmount;
    ops.disk_abort = zipfs_disk_abort;
    ops.freespace = zipfs_freespace;
    ops.flush = zipfs_flush;
    ops.open = zipfs_open;
    ops.close = zipfs_close;
    ops.seek = zipfs_seek;
    ops.read = zipfs_read;
    ops.write = zipfs_write;
    ops.utime = zipfs_utime;
    ops.set_attributes = zipfs_set_attributes;
    ops.get_attributes = zipfs_get_attributes;
    ops.truncate = zipfs_truncate;
    ops.remove = zipfs_delete;
    ops.rename = zipfs_rename;
    ops.find_first = zipfs_find_first;
    ops.find_next = zipfs_find_next;
    ops.find_done = zipfs_find_done;
    ops.make_dir = zipfs_make_dir;
    ops.remove_dir = zipfs_remove_dir;
    ops.get_current_dir = zipfs_get_current_dir;
    ops.make_current_dir = zipfs_make_current_dir;
    ops.free_current_dir = zipfs_free_current_dir;
    ops.release = zipfs_release;
    ops.reclaim = zipfs_reclaim;
    return NU_Register_File_System("ZIPFS", &ops);
}

void zipfs_reclaim(unsigned short dev)
{
    console_printf("OS FS: %s: dh: %d\n", "zipfs_reclaim", dev);
}

void zipfs_release(unsigned short dev)
{
    console_printf("OS FS: %s: dh: %d\n", "zipfs_release", dev);
}

int zipfs_freespace(unsigned short dev, unsigned char *cluster_sectors, unsigned short *sector_size,
                    unsigned int *free_clusters, unsigned int *clusters)
{
    console_printf("OS FS: %s: dh: %d\n", "zipfs_freespace", dev);
    return 0;
}

int zipfs_get_format_info(unsigned short dev)
{
    console_printf("OS FS: %s: dh: %d\n", "zipfs_get_format_info", dev);
    return 0;
}

int zipfs_rename(const char *path, const char *new_path)
{
    console_printf("OS FS: %s\n", "zipfs_rename");
    return NUF_ACCES;
}

int zipfs_remove_dir(const char *path)
{
    console_printf("OS FS: %s:%s\n", "zipfs_remove_dir", path);
    return NUF_ACCES;
}

int zipfs_make_dir(const char *path)
{
    console_printf("OS FS: %s:%s\n", "zipfs_make_dir", path);
    return NUF_ACCES;
}

int zipfs_flush(int fd)
{
    console_printf("OS FS: %s: fd: %d\n", "zipfs_flush", fd);
    return NUF_ACCES;
}

int zipfs_truncate(int fd, int offset)
{
    console_printf("OS FS: %s: fd: %d\n", "zipfs_truncate", fd);
    return NUF_ACCES;
}

int zipfs_get_attributes(unsigned char *attributes, const char *path)
{
    console_printf("OS FS: %s\n", "zipfs_get_attributes");
    return 0;
}

int zipfs_set_attributes(const char *path, unsigned char attributes)
{
    console_printf("OS FS: %s\n", "zipfs_set_attributes");
    return NUF_ACCES;
}

int zipfs_utime(struct DirEntry *entry, unsigned short access_date, unsigned short access_time, unsigned short update_date,
                unsigned short update_time, unsigned short create_date, unsigned short create_time)
{
    console_printf("OS FS: %s\n", "zipfs_utime");
    return 0;
}

int zipfs_delete(const char *path)
{
    console_printf("OS FS: %s: %s\n", "zipfs_delete", path);
    return NUF_ACCES;
}

unsigned int zipfs_write(int fd, const void *src, unsigned int len)
{
    console_printf("OS FS: %s: fd: %d\n", "zipfs_write", fd);
    return 0;
}

int zipfs_disk_abort(unsigned short dev)
{
    console_printf("OS FS: %s: dh: %d\n", "zipfs_disk_abort", dev);
    return 0;
}

int zipfs_get_current_dir(unsigned short dev, const char *dir, char *dst)
{
    char *current = 0;
    int ret = FILE_Mount_Get_Current_Dir(dev, &current);

    if (ret == 0 && current)
        strncpy(dst, current, strlen(current) + 1);
    else
        strncpy(dst, "\\", 2);
    return ret;
}

int zipfs_free_current_dir(unsigned short dev, char *dir)
{
    return DMC_Deallocate_Memory(dir);
}

int zipfs_find_done(struct DirEntry *entry)
{
    if (entry->search) {
        DMC_Deallocate_Memory(entry->search);
        entry->search = 0;
    }
    return 0;
}

/* allocate the full name of a folder, with \ at the end. */
int zipfs_make_current_dir(unsigned short dev, const char *path, char **dir)
{
    char *full, *current;
    int ret;

    if (strlen(path) > 255)
        return NUF_LONGPATH;
    if (path[1] == ':')
        path += 2;
    ret = DMC_Allocate_Memory(g_zipfs_pool, (void **)&full, 256, 0);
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

/* write a zip to a device. */
int zipfs_format(unsigned short dev, const void *params)
{
    const struct ZipfsFormat *f = params;
    struct FileDevInfo info;
    unsigned char *buf = 0;
    struct ZipDiskHeader *header;
    const unsigned char *src = 0;
    unsigned int total, len, left, count, sector, n;
    int ret;

    ret = FILE_Dev_Ioctl(dev, FILE_DEV_GET_INFO, &info);
    if (ret)
        goto done;
    if (ZIPFS_BUFFER % info.sector_size) {
        ret = FS_ERR_FORMAT;
        goto done;
    }
    if (info.sector_size * info.sectors < f->size) {
        info.sectors = f->size / info.sector_size + 1;
        ret = FILE_Dev_Ioctl(dev, FILE_DEV_SET_SIZE, &info);
        if (ret)
            goto done;
    }
    ret = FILE_Dev_Ioctl(dev, FILE_DEV_ERASE, &info);
    if (ret)
        goto done;
    ret = DMC_Allocate_Memory(g_zipfs_pool, (void **)&buf, ZIPFS_BUFFER, 0);
    if (ret)
        goto done;

    header = (struct ZipDiskHeader *)buf;
    header->size = f->size + sizeof(*header);
    memset(header->name, 0, sizeof(header->name));
    strncpy(header->name, f->name, sizeof(header->name));
    total = header->size;
    len = (total < ZIPFS_BUFFER ? total : ZIPFS_BUFFER) - sizeof(*header);
    switch (f->where) {
    case ZIP_IN_FILE:
        len = fread(buf + sizeof(*header), 1, len, f->file);
        break;
    case ZIP_IN_MEMORY:
        src = f->memory;
        memcpy(buf + sizeof(*header), src, len);
        src += len;
        break;
    }
    len += sizeof(*header);
    count = len / info.sector_size;
    if (len % info.sector_size)
        count++;
    ret = FILE_Dev_IO(dev, 0, buf, count, 0);
    if (ret)
        goto done;
    left = total - len;
    if (left == 0)
        goto done;

    switch (f->where) {
    case ZIP_IN_FILE:
        sector = count;
        do {
            len = fread(buf, 1, ZIPFS_BUFFER, f->file);
            n = len / info.sector_size;
            if (len != ZIPFS_BUFFER) {
                n++;
                memset(buf + len, 0xFF, ZIPFS_BUFFER - len);
            }
            ret = FILE_Dev_IO(dev, sector, buf, n, 0);
            sector += n;
            if (ret)
                break;
        } while (len == ZIPFS_BUFFER);
        break;
    case ZIP_IN_MEMORY:
        n = (header->size - ZIPFS_BUFFER) / info.sector_size;
        ret = FILE_Dev_IO(dev, count, (void *)src, n, 0);
        if (ret)
            break;
        len = n * info.sector_size;
        left -= len;
        if (left) {
            memset(buf, 0xFF, ZIPFS_BUFFER);
            memcpy(buf, src + len, left);
            ret = FILE_Dev_IO(dev, count + n, buf, 1, 0);
        }
        break;
    }
done:
    if (buf)
        DMC_Deallocate_Memory(buf);
    return ret;
}

/* read bytes of the device; 1 if that worked. */
int zipfs_read_zip(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len)
{
    struct ZipfsMount *mount = (struct ZipfsMount *)src->memory;
    unsigned char *out = dst;
    unsigned int sector = zipfs_round_down(mount, pos) / mount->sector_size;
    unsigned int n;
    unsigned int sector_size = mount->sector_size;
    int ret = 0;

    if (pos != sector * mount->sector_size) {
        ret = FILE_Dev_IO(mount->dev, sector + src->start, mount->buffer, 1, 1);
        if (ret == 0) {
            unsigned short skip = pos % sector_size;

            sector++;
            n = skip + len < mount->sector_size ? len : mount->sector_size - skip;
            memcpy(dst, mount->buffer + skip, n);
            len -= n;
            out = (unsigned char *)dst + n;
        }
    }
    if (len) {
        if (len >= mount->sector_size) {
            n = len / mount->sector_size;
            ret = FILE_Dev_IO(mount->dev, sector + src->start, out, n, 1);
            if (ret == 0) {
                len -= n * mount->sector_size;
                sector += n;
                out += n * mount->sector_size;
            }
        }
        if (len) {
            ret = FILE_Dev_IO(mount->dev, sector + src->start, mount->buffer, 1, 1);
            if (ret == 0)
                memcpy(out, mount->buffer, len);
        }
    }
    return ret == 0;
}

/* read the zip itself. */
unsigned int zipfs_read_raw(struct OpenFile *f, void *dst, unsigned int len)
{
    struct ZipfsMount *mount = 0;
    struct ZipSource src;

    FILE_Mount_Get_Data(f->dev, &mount);
    if (!mount)
        return 0;
    src.start = 0;
    src.memory = mount;
    if (f->pos + len > f->size)
        len = f->size - f->pos;
    if (len == 0)
        return len;
    if (!zipfs_read_zip(dst, &src, f->pos + sizeof(struct ZipDiskHeader), len))
        return 0;
    f->pos += len;
    return len;
}

int zipfs_find_next(struct DirEntry *entry)
{
    struct ZipfsSearch *s = entry->search;
    struct ZipEntry *e;
    char short_name[9], ext[4];
    unsigned int len;

    for (e = zip_cursor_next(&s->cursor); e; e = zip_cursor_next(&s->cursor)) {
        memset(s->name, 0, sizeof(s->name));
        len = e->name_len < 255 ? e->name_len : 255;
        memcpy(s->name, ZIP_ENTRY_NAME(e), len);
        if (s->name[len - 1] == '/')
            s->name[len - 1] = 0;
        path_get_dir(s->name, s->entry_dir);
        path_get_name(s->name, s->name);
        path_split_name(s->name, short_name, ext);
        if (strcmp(s->entry_dir, s->dir) == 0 && FILE_Name_Matches(s->name, s->pattern)) {
            break;
        }
    }
    if (e) {
            entry->size = e->size;
            strncpy(entry->name, s->name, sizeof(entry->name));
            FILE_Make_Short_Name(entry->short_name, entry->short_ext, short_name, ext);
            entry->attributes = FILE_ATTR_READ_ONLY;
            if (zip_entry_is_empty(e))
                entry->attributes |= FILE_ATTR_DIR;
        return 0;
    }
    DMC_Deallocate_Memory(entry->search);
    entry->search = 0;
    return NUF_NOFILE;
}

int zipfs_find_first(struct DirEntry *entry, char *pattern)
{
    struct ZipfsSearch *s = 0;
    char *dir = 0;
    struct ZipfsMount *mount = 0;
    char short_name[9], ext[4];

    FILE_Mount_Get_Data(entry->dev, &mount);
    if (!mount)
        return NUF_NOT_OPENED;
    path_to_slashes(pattern);
    if (strcmp(pattern, ZIP_ITSELF) == 0) {
        path_split_name(mount->header.name, short_name, ext);
        entry->size = mount->header.size - sizeof(mount->header);
        strncpy(entry->name, mount->header.name, sizeof(entry->name));
        FILE_Make_Short_Name(entry->short_name, entry->short_ext, short_name, ext);
        entry->attributes = FILE_ATTR_READ_ONLY;
        entry->search = 0;
        return 0;
    }
    if (DMC_Allocate_Memory(g_zipfs_pool, (void **)&s, sizeof(*s), 0))
        return NUF_NO_MEMORY;
    entry->search = s;
    if (FILE_Mount_Get_Current_Dir(entry->dev, &dir) == 0 && dir)
        path_join_slashes(dir, pattern, s->dir);
    else
        path_join_slashes("/", pattern, s->dir);
    path_get_name(s->dir, s->pattern);
    path_get_dir(s->dir, s->entry_dir);
    strcpy(s->dir, s->entry_dir + 1);
    zip_cursor_init(mount->zip, &s->cursor);
    return zipfs_find_next(entry);
}

int zipfs_close(int fd)
{
    struct OpenFile *f = open_file_get(fd);

    if (!f)
        return NUF_NOT_OPENED;
    if (f->file)
        zip_file_close(f->file);
    open_file_free(fd);
    return 0;
}

int zipfs_seek(int fd, int offset, int whence)
{
    struct OpenFile *f = open_file_get(fd);

    if (!f)
        return NUF_NOT_OPENED;
    if (f->file)
        return zip_file_seek(f->file, offset, whence);
    return zipfs_seek_raw(f, offset, whence);
}

unsigned int zipfs_read(int fd, void *dst, unsigned int len)
{
    struct OpenFile *f = open_file_get(fd);

    if (!f)
        return 0;
    if (f->file)
        return zip_file_read(f->file, dst, len);
    return zipfs_read_raw(f, dst, len);
}

/* returns the number of the open file. */
int zipfs_open(unsigned short dev, char *path, unsigned int flags, int mode)
{
    char *dir = 0;
    struct ZipfsMount *mount = 0;
    struct ZipFile *file;
    char full[256];
    char *name;
    int itself = 0;
    unsigned int size = 0;

    FILE_Mount_Get_Data(dev, &mount);
    if (!mount)
        return NUF_NOT_OPENED;
    path_to_slashes(path);
    if (strcmp(path, ZIP_ITSELF) == 0) {
        itself = 1;
        size = mount->header.size - sizeof(mount->header);
    }
    if (FILE_Mount_Get_Current_Dir(dev, &dir) == 0 && dir)
        path_join_slashes(dir, path, full);
    else
        path_join_slashes("/", path, full);
    name = full;
    if (*name == '/')
        name++;
    if (itself) {
        file = 0;
    } else {
        file = zip_file_open(mount->zip, name);
        if (!file)
            return NUF_NOFILE;
        size = file->entry->size;
    }
    return open_file_add(dev, file, size);
}

int zipfs_unmount(unsigned short dev)
{
    struct ZipfsMount *mount = 0;
    int ret = FILE_Mount_Get_Data(dev, &mount);

    if (!mount)
        return FS_ERR_NOT_MOUNTED;
    zip_close(mount->zip);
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

int zipfs_mount(unsigned short dev, const void *params)
{
    struct FileDevInfo info;
    struct ZipfsMount *mount = 0;
    struct ZipDiskHeader *header;
    unsigned int count;
    int ret;

    ret = FILE_Dev_Ioctl(dev, FILE_DEV_GET_INFO, &info);
    if (ret)
        goto fail;
    ret = DMC_Allocate_Memory(g_zipfs_pool, (void **)&mount, sizeof(*mount), 0);
    if (ret)
        goto fail;
    mount->sector_size = info.sector_size;
    mount->buffer = 0;
    ret = DMC_Allocate_Memory(g_zipfs_pool, (void **)&mount->buffer, ZIPFS_BUFFER, 0);
    if (ret)
        goto fail;
    if (mount->sector_size > ZIPFS_BUFFER) {
        ret = FS_ERR_SECTOR_SIZE;
        goto fail;
    }
    count = sizeof(*header) / mount->sector_size + 1;
    if (count * mount->sector_size > ZIPFS_BUFFER) {
        ret = FS_ERR_SECTOR_SIZE;
        goto fail;
    }
    ret = FILE_Dev_IO(dev, 0, mount->buffer, count, 1);
    if (ret)
        goto fail;
    header = (struct ZipDiskHeader *)mount->buffer;
    memcpy(&mount->header, header, sizeof(*header));
    if (header->size > info.sectors * info.sector_size) {
        ret = FS_ERR_DEVICE_SIZE;
        goto fail;
    }
    mount->dev = dev;
    mount->zip = zip_open(mount, 0, zipfs_read_zip, header->size);
    if (!mount->zip) {
        ret = FS_ERR_NOT_FORMATTED;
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

int zipfs_init(void)
{
    g_zipfs_pool = pool_table_get(36, 0);
    return open_files_init();
}
