/* CFLAGS: -Os -fstack-protector */
/* Reading .zip files from memory or from the NAND. */

#include "zip.h"
#include "libc.h"
#include "nand_client.h"
#include "str_compare.h"
#include "uart.h"
#include "zlib.h"

#define ZIP_HEADER_SIGNATURE 0x04034B50     /* "PK" 3 4: in front of each file */
#define ZIP_ENTRY_SIGNATURE 0x02014B50      /* "PK" 1 2 */
#define ZIP_END_SIGNATURE 0x06054B50        /* "PK" 5 6 */
#define ZIP_END_SIZE 22

#define ZIP_STORED 0
#define ZIP_DEFLATED 8

#define ZIP_PIECE 2048
#define ZLIB_HEADER_VERSION "1.2.1"         /* this code was built with the header of an older zlib */

enum { SEEK_FROM_START, SEEK_FROM_HERE, SEEK_FROM_END };

/* Header in front of each file, followed by the name and the extra field. */
struct ZipHeader {
    unsigned int signature;         /* +0x00 */
    unsigned short version;         /* +0x04 */
    unsigned short flags;           /* +0x06 */
    unsigned short method;          /* +0x08 */
    unsigned short time;            /* +0x0A */
    unsigned short date;            /* +0x0C */
    unsigned int crc;               /* +0x0E */
    unsigned int packed_size;       /* +0x12 */
    unsigned int size;              /* +0x16 */
    unsigned short name_len;        /* +0x1A */
    unsigned short extra_len;       /* +0x1C */
} __attribute__((packed));

/* A file in a zip that is being read. */
struct ZipFile {
    const struct Zip *zip;          /* +0x00 */
    const struct ZipEntry *entry;   /* +0x04 */
    unsigned int start;             /* +0x08: of the data in the zip */
    unsigned int pos;               /* +0x0C: bytes read from the zip */
    unsigned int out_pos;           /* +0x10: bytes unpacked */
    z_stream stream;                /* +0x14 */
    unsigned char *in;              /* +0x4C */
    unsigned int in_size;           /* +0x50 */
    int status;                     /* +0x54: last result of inflate() */
};

/* 1 for a folder or an empty file. */
int zip_entry_is_empty(const struct ZipEntry *entry)
{
    return entry->size == 0 && !(entry->flags & 1);
}

/* 1 for a file with contents that is not encrypted. */
int zip_entry_has_data(const struct ZipEntry *entry)
{
    return entry->size != 0 && !(entry->flags & 1);
}

/* start at the first entry. */
void zip_cursor_init(const struct Zip *zip, struct ZipCursor *cur)
{
    cur->next = zip->dir;
    cur->left = zip->end.dir_size;
}

/* read bytes of the zip; 0 if that fails. */
int zip_read(void *dst, unsigned int pos, unsigned int len, const struct Zip *zip)
{
    if (!zip || !zip->source)
        return 0;
    return zip->source->read(dst, zip->source, pos, len);
}

/* 1 if the bytes are all inside the zip. */
int zip_source_has(const struct ZipSource *src, unsigned int pos, unsigned int len)
{
    return pos + len <= src->size;
}

unsigned int zip_entry_count(const struct Zip *zip)
{
    return zip->end.count;
}

/* check that the header in front of a file says the same as its entry; header_len gets its whole length. */
int zip_check_header(const struct Zip *zip, const struct ZipEntry *entry, unsigned int *header_len)
{
    struct ZipHeader h;
    int ok = zip_read(&h, entry->header_pos + zip->base, sizeof(h), zip);

    if (ok) {
        ok = h.signature == ZIP_HEADER_SIGNATURE && h.method == entry->method && h.size == entry->size;
        if (header_len && ok)
            *header_len = h.extra_len + h.name_len + sizeof(h);
    }
    return ok;
}

/* position of a file's data. */
int zip_find_data(const struct Zip *zip, const struct ZipEntry *entry, unsigned int *pos)
{
    unsigned int header_len;
    int ok = 0;

    if (zip && entry) {
        ok = zip_check_header(zip, entry, &header_len);
        if (ok && pos)
            *pos = entry->header_pos + zip->base + header_len;
    }
    return ok;
}

/* the caller's buffer already has the file. */
int zip_output_keep(void *data, struct ZipOutput *out, unsigned int len)
{
    return 1;
}

/* read from a file that is not packed. */
unsigned int zip_file_read_stored(struct ZipFile *f, void *dst, unsigned int len)
{
    int ok;

    if (len > f->entry->size - f->pos)
        return 0;
    ok = zip_read(dst, f->pos + f->start, len, f->zip);
    f->pos += len;
    return ok ? len : 0;
}

/* go to another place; in a packed file only to the start, the end or where it is. */
int zip_file_seek(struct ZipFile *f, int offset, int whence)
{
    int size = f->entry->size;
    int pos = f->pos;
    int ret = -1;

    switch (whence) {
    case SEEK_FROM_START:
        break;
    case SEEK_FROM_HERE:
        offset += pos;
        break;
    case SEEK_FROM_END:
        offset += size;
        break;
    default:
        return ret;
    }
    if (offset > size || offset < 0)
        return ret;
    if (f->entry->method == ZIP_DEFLATED) {
        if (offset == 0 || offset == size || offset == pos)
            goto ok;
        return ret;
    }
ok:
    f->pos = offset;
    ret = offset;
    return ret;
}

/* unpack the next bytes. */
unsigned int zip_file_read_packed(struct ZipFile *f, void *dst, unsigned int len)
{
    unsigned int n;

    f->stream.next_out = dst;
    f->stream.avail_out = len;
    while (f->stream.avail_out != 0 && f->status != Z_STREAM_END) {
        n = f->entry->packed_size - f->pos;
        if (n != 0 && f->stream.avail_in == 0) {
            if (n >= f->in_size)
                n = f->in_size;
            if (!zip_read(f->in, f->pos + f->start, n, f->zip))
                break;
            f->pos += n;
            f->stream.avail_in = n;
            f->stream.next_in = f->in;
        }
        f->status = inflate(&f->stream, Z_NO_FLUSH);
    }
    n = len - f->stream.avail_out;
    f->out_pos += n;
    return n;
}

/* read the next bytes of a file. */
unsigned int zip_file_read(struct ZipFile *f, void *dst, unsigned int len)
{
    unsigned int left;

    if (f->entry->method == ZIP_DEFLATED) {
        left = f->entry->size - f->out_pos;
        if (len >= left)
            len = left;
        return zip_file_read_packed(f, dst, len);
    }
    left = f->entry->size - f->pos;
    if (len >= left)
        len = left;
    return zip_file_read_stored(f, dst, len);
}

/* unpack one piece of input; done is set at the end and after an error. */
int zip_inflate_piece(z_stream *stream, unsigned char *in, unsigned int len, int *done)
{
    stream->next_in = in;
    stream->avail_in = len;
    switch (inflate(stream, Z_NO_FLUSH)) {
    case Z_OK:
        *done = 0;
        return 1;
    case Z_STREAM_END:
        *done = 1;
        return 1;
    default:
        *done = 1;
        return 0;
    }
}

/* free a buffer, unless it is the caller's. */
void zip_output_free(struct ZipOutput *out, void *buffer)
{
    if (buffer != out->buffer)
        free(buffer);
}

void zip_close(struct Zip *zip)
{
    if (!zip)
        return;
    if (zip->dir)
        free(zip->dir);
    if (zip->source)
        free(zip->source);
    free(zip);
}

/* the caller's buffer, or a new one if that is too small. */
void *zip_output_alloc(struct ZipOutput *out, unsigned int size)
{
    if (out->size >= size)
        return out->buffer;
    return malloc(size);
}

/* copy a file that is not packed. */
int zip_extract_stored(const struct Zip *zip, const struct ZipEntry *entry, struct ZipOutput *out)
{
    unsigned int pos;
    void *buffer;

    if (!zip_find_data(zip, entry, &pos))
        return ZIP_ERR_HEADER;
    buffer = zip_output_alloc(out, entry->size);
    if (!buffer)
        return ZIP_ERR_MEMORY;
    if (!zip_read(buffer, pos, entry->size, zip))
        return ZIP_ERR_READ;
    if (!out->done(buffer, out, entry->size))
        return ZIP_ERR_WRITE;
    zip_output_free(out, buffer);
    return 0;
}

void zip_print_error(int err)
{
    if (err == 0)
        return;
    switch (err) {
    case ZIP_ERR_READ:
        console_printf("*** error reading resource bundle ***\r\n");
        break;
    case ZIP_ERR_WRITE:
        console_printf("*** error writing file ***\r\n");
        break;
    case ZIP_ERR_MEMORY:
        console_printf("*** error allocating memory ***\r\n");
        break;
    case ZIP_ERR_INFLATE:
        console_printf("*** error inflating file ***\r\n");
        break;
    case ZIP_ERR_MAKE_DIR:
        console_printf("*** error creating directory ***\r\n");
        break;
    case ZIP_ERR_OPEN:
        console_printf("*** error opening file ***\r\n");
        break;
    default:
        console_printf("*** error (unspecified) ***\r\n");
        break;
    }
}

int zip_inflate_end(z_stream *stream)
{
    inflateEnd(stream);
    return 1;
}

void zip_file_close(struct ZipFile *f)
{
    if (!f)
        return;
    if (f->entry->method == ZIP_DEFLATED) {
        zip_inflate_end(&f->stream);
        free(f->in);
    }
    free(f);
}

/* start to unpack data with a zlib or gzip header. */
int zip_inflate_init_header(z_stream *stream, unsigned char *out, unsigned int size)
{
    stream->zalloc = 0;
    stream->zfree = 0;
    stream->opaque = 0;
    stream->avail_in = 0;
    stream->next_in = 0;
    stream->next_out = out;
    stream->avail_out = size;
    return inflateInit2_(stream, 32 + 15, ZLIB_HEADER_VERSION, sizeof(*stream)) == Z_OK;
}

/* start to unpack data without a header, as zip files have it. */
int zip_inflate_init(z_stream *stream, unsigned char *out, unsigned int size)
{
    stream->zalloc = 0;
    stream->zfree = 0;
    stream->opaque = 0;
    stream->avail_in = 0;
    stream->next_in = 0;
    stream->next_out = out;
    stream->avail_out = size;
    return inflateInit2_(stream, -15, ZLIB_HEADER_VERSION, sizeof(*stream)) == Z_OK;
}

/* unpack a file. */
int zip_extract_packed(const struct Zip *zip, const struct ZipEntry *entry, struct ZipOutput *out)
{
    z_stream stream;
    int done = 0;
    unsigned int pos;
    unsigned int left;
    unsigned short n;
    unsigned char *buffer;
    unsigned char *in = 0;
    int err;

    if (!zip_find_data(zip, entry, &pos))
        return ZIP_ERR_HEADER;
    buffer = zip_output_alloc(out, entry->size);
    if (!buffer || !(in = malloc(ZIP_PIECE))) {
        err = ZIP_ERR_MEMORY;
        goto cleanup;
    }
    if (!zip_inflate_init(&stream, buffer, entry->size)) {
        err = ZIP_ERR_INFLATE;
        goto cleanup;
    }
    left = entry->packed_size;
    while (left != 0) {
        n = left < ZIP_PIECE ? left : ZIP_PIECE;
        left -= n;
        if (!zip_read(in, pos, n, zip)) {
            err = ZIP_ERR_READ;
            goto cleanup;
        }
        if (!done && !zip_inflate_piece(&stream, in, n, &done)) {
            zip_inflate_end(&stream);
            err = ZIP_ERR_INFLATE;
            goto cleanup;
        }
        pos += n;
    }
    zip_inflate_end(&stream);
    err = out->done(buffer, out, entry->size) ? 0 : ZIP_ERR_WRITE;
cleanup:
    if (in)
        free(in);
    if (buffer)
        zip_output_free(out, buffer);
    return err;
}

int zip_extract(const struct Zip *zip, const struct ZipEntry *entry, struct ZipOutput *out)
{
    if (zip && entry && out) {
        if (entry->method == ZIP_STORED)
            return zip_extract_stored(zip, entry, out);
        return zip_extract_packed(zip, entry, out);
    }
    return ZIP_ERR_ARGUMENT;
}

/* extract a file to memory that has room for it. */
int zip_extract_to(const struct Zip *zip, const struct ZipEntry *entry, void *dst, unsigned int size)
{
    struct ZipOutput out;

    if (!dst)
        return ZIP_ERR_ARGUMENT;
    out.buffer = dst;
    out.done = zip_output_keep;
    out.size = size;
    if (size < entry->size)
        return ZIP_ERR_ARGUMENT;
    return zip_extract(zip, entry, &out);
}

/* ZipSource.read for a zip in memory. */
int zip_read_memory(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len)
{
    if (!zip_source_has(src, pos, len))
        return 0;
    memcpy(dst, (const unsigned char *)src->memory + (pos + src->start), len);
    return 1;
}

/* entry at the cursor, which moves on to the next one; 0 at the end. */
struct ZipEntry *zip_cursor_next(struct ZipCursor *cur)
{
    struct ZipEntry copy;
    struct ZipEntry *entry;

    if (cur->left <= sizeof(copy))
        return 0;
    memcpy(&copy, cur->next, sizeof(copy));
    if (copy.signature != ZIP_ENTRY_SIGNATURE)
        return 0;
    entry = (struct ZipEntry *)cur->next;
    cur->next += sizeof(copy) + copy.name_len + copy.extra_len + copy.comment_len;
    cur->left -= sizeof(copy) + copy.name_len + copy.extra_len + copy.comment_len;
    return entry;
}

/* entry of a file with contents. */
struct ZipEntry *zip_find_entry(const struct Zip *zip, const char *name)
{
    struct ZipCursor cur;
    struct ZipEntry *entry;
    struct ZipEntry *found = 0;

    if (zip && name) {
        zip_cursor_init(zip, &cur);
        for (entry = zip_cursor_next(&cur); entry; entry = zip_cursor_next(&cur)) {
            if (zip_entry_has_data(entry) && entry->name_len == strlen(name)
                && strncmp(name, ZIP_ENTRY_NAME(entry), entry->name_len) == 0) {
                found = entry;
                break;
            }
        }
    }
    return found;
}

/* open a file in a zip; packed data is read in pieces of in_size bytes. */
struct ZipFile *zip_file_open_buffered(const struct Zip *zip, const char *name, unsigned int in_size)
{
    struct ZipEntry *entry = zip_find_entry(zip, name);
    struct ZipFile *f;
    unsigned int start;

    if (!entry || !zip_find_data(zip, entry, &start))
        return 0;
    f = malloc(sizeof(*f));
    if (f) {
        f->zip = zip;
        f->entry = entry;
        f->start = start;
        f->pos = 0;
        f->in_size = in_size;
        if (entry->method == ZIP_DEFLATED) {
            f->status = Z_OK;
            f->in = malloc(in_size);
            if (!f->in || !zip_inflate_init(&f->stream, 0, 0)) {
                free(f);
                return 0;
            }
            f->stream.next_in = f->in;
            f->out_pos = 0;
        }
    }
    return f;
}

struct ZipFile *zip_file_open(const struct Zip *zip, const char *name)
{
    return zip_file_open_buffered(zip, name, 1024);
}

/* number of files with contents. */
int zip_count_files(const struct Zip *zip)
{
    struct ZipCursor cur;
    struct ZipEntry *entry;
    int n = 0;

    if (zip) {
        zip_cursor_init(zip, &cur);
        for (entry = zip_cursor_next(&cur); entry; entry = zip_cursor_next(&cur)) {
            if (zip_entry_has_data(entry))
                n++;
        }
    }
    return n;
}

/* ZipSource.read for a zip in the NAND. */
int zip_read_nand(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len)
{
    if (!zip_source_has(src, pos, len))
        return 0;
    return nand_read_skip_bad(dst, len, pos + src->start, 0, 0, 0);
}

/* read the directory of a zip. */
struct Zip *zip_open_source(struct ZipSource *src)
{
    unsigned char end[ZIP_END_SIZE];
    struct ZipEnd *e;
    struct Zip *zip;

    if (!src || src->size < ZIP_END_SIZE || !src->read(end, src, src->size - ZIP_END_SIZE, ZIP_END_SIZE)
        || *(unsigned int *)end != ZIP_END_SIGNATURE)
        return 0;
    e = (struct ZipEnd *)(end + 4);
    if (src->size < e->dir_pos + e->dir_size + ZIP_END_SIZE)
        return 0;
    zip = malloc(sizeof(*zip));
    if (!zip)
        return zip;
    memset(zip, 0, sizeof(*zip));
    zip->end = *e;
    zip->source = src;
    if (e->dir_size != 0) {
        zip->dir = malloc(e->dir_size);
        if (zip->dir) {
            zip->base = src->size - e->dir_size - e->dir_pos - ZIP_END_SIZE;
            if (!zip_read(zip->dir, zip->base + e->dir_pos, e->dir_size, zip)) {
                free(zip->dir);
                free(zip);
                return 0;
            }
        } else {
            free(zip);
            return 0;
        }
    }
    return zip;
}

struct Zip *zip_open(const void *memory, unsigned int start,
                     int (*read)(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len), unsigned int size)
{
    struct ZipSource *src = malloc(sizeof(*src));
    struct Zip *zip;

    if (!src)
        return 0;
    src->memory = memory;
    src->start = start;
    src->read = read;
    src->size = size;
    zip = zip_open_source(src);
    if (!zip)
        free(src);
    return zip;
}

/* open a zip that is a file in another one and is not packed there. */
struct Zip *zip_open_inner(const struct Zip *zip, const struct ZipEntry *entry)
{
    unsigned int header_len;
    unsigned int pos;
    unsigned int size;
    struct ZipSource *src;

    if (zip && entry && zip_check_header(zip, entry, &header_len)) {
        pos = entry->header_pos + zip->base + header_len;
        size = entry->size;
        src = zip->source;
        if (zip_source_has(src, pos, size))
            return zip_open(src->memory, pos + src->start, src->read, size);
    }
    return 0;
}

struct Zip *zip_open_memory(const void *data, unsigned int size)
{
    return zip_open(data, 0, zip_read_memory, size);
}

/* unpacked size of a file in a zip in memory. */
unsigned int zip_mem_file_size(const void *data, unsigned int data_len, const char *name)
{
    struct Zip *zip = zip_open_memory(data, data_len);
    struct ZipEntry *entry;
    unsigned int size = 0;

    if (!zip)
        return 0;
    entry = zip_find_entry(zip, name);
    if (entry)
        size = entry->size;
    zip_close(zip);
    return size;
}

/* extract a file of a zip in memory. */
void zip_mem_read_file(const void *data, unsigned int data_len, const char *name, void *dst, unsigned int len)
{
    struct Zip *zip = zip_open_memory(data, data_len);
    struct ZipEntry *entry;

    if (!zip)
        return;
    entry = zip_find_entry(zip, name);
    if (entry)
        zip_extract_to(zip, entry, dst, len);
    zip_close(zip);
}

struct Zip *zip_open_nand(unsigned int addr, unsigned int size)
{
    return zip_open(0, addr, zip_read_nand, size);
}
