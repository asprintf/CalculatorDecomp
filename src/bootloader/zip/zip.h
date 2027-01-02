#ifndef ZIP_H
#define ZIP_H

/* Reading .zip files from memory or from the NAND. */

#include "zlib.h"

/* Entry of the zip's directory, followed by the name (without a zero at the end), the extra field and the comment. */
struct ZipEntry {
    unsigned int signature;         /* +0x00: ZIP_ENTRY_SIGNATURE */
    unsigned short made_by;         /* +0x04 */
    unsigned short version;         /* +0x06 */
    unsigned short flags;           /* +0x08: bit 0 = encrypted */
    unsigned short method;          /* +0x0A */
    unsigned short time;            /* +0x0C */
    unsigned short date;            /* +0x0E */
    unsigned int crc;               /* +0x10 */
    unsigned int packed_size;       /* +0x14 */
    unsigned int size;              /* +0x18 */
    unsigned short name_len;        /* +0x1C */
    unsigned short extra_len;       /* +0x1E */
    unsigned short comment_len;     /* +0x20 */
    unsigned short disk;            /* +0x22 */
    unsigned short attributes;      /* +0x24 */
    unsigned int ext_attributes;    /* +0x26 */
    unsigned int header_pos;        /* +0x2A: of the file's own header */
} __attribute__((packed));

#define ZIP_ENTRY_NAME(entry) ((const char *)((entry) + 1))

/* Where the bytes of a zip come from. */
struct ZipSource {
    unsigned int start;             /* +0x00: of the zip in this source */
    const void *memory;             /* +0x04: 0 for the NAND */
    int (*read)(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len);
    unsigned int size;              /* +0x0C */
};

/* End of the zip's directory, without the signature in front of it. */
struct ZipEnd {
    unsigned short disk;            /* +0x00 */
    unsigned short dir_disk;        /* +0x02 */
    unsigned short disk_count;      /* +0x04 */
    unsigned short count;           /* +0x06: entries in the directory */
    unsigned int dir_size;          /* +0x08 */
    unsigned int dir_pos;           /* +0x0C */
    unsigned short comment_len;     /* +0x10 */
};

/* An open zip. */
struct Zip {
    struct ZipEnd end;              /* +0x00 */
    unsigned char *dir;             /* +0x14: copy of the directory */
    struct ZipSource *source;       /* +0x18 */
    unsigned int base;              /* +0x1C: bytes in front of the first file */
};

/* Position in the directory. */
struct ZipCursor {
    unsigned char *next;            /* +0x00 */
    unsigned int left;              /* +0x04: bytes */
};

/* Where an unpacked file goes. */
struct ZipOutput {
    void *buffer;                   /* +0x00 */
    int (*done)(void *data, struct ZipOutput *out, unsigned int len);   /* +0x04: gets the unpacked file */
    unsigned int size;              /* +0x08: of the buffer; a larger one is allocated if it is too small */
};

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

enum {
    ZIP_ERR_READ = -1,
    ZIP_ERR_WRITE = -2,
    ZIP_ERR_MEMORY = -3,
    ZIP_ERR_INFLATE = -4,
    ZIP_ERR_ARGUMENT = -5,
    ZIP_ERR_HEADER = -6,
    ZIP_ERR_MAKE_DIR = -7,
    ZIP_ERR_OPEN = -8
};

/* entries */
int zip_entry_is_empty(const struct ZipEntry *entry);
int zip_entry_has_data(const struct ZipEntry *entry);
void zip_cursor_init(const struct Zip *zip, struct ZipCursor *cur);
struct ZipEntry *zip_cursor_next(struct ZipCursor *cur);
struct ZipEntry *zip_find_entry(const struct Zip *zip, const char *name);
unsigned int zip_entry_count(const struct Zip *zip);
int zip_count_files(const struct Zip *zip);

/* bytes of a zip */
int zip_read(void *dst, unsigned int pos, unsigned int len, const struct Zip *zip);
int zip_source_has(const struct ZipSource *src, unsigned int pos, unsigned int len);
int zip_read_memory(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len);
int zip_read_nand(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len);
int zip_check_header(const struct Zip *zip, const struct ZipEntry *entry, unsigned int *header_len);
int zip_find_data(const struct Zip *zip, const struct ZipEntry *entry, unsigned int *pos);

/* open and close */
struct Zip *zip_open_source(struct ZipSource *src);
struct Zip *zip_open(const void *memory, unsigned int start,
                     int (*read)(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len), unsigned int size);
struct Zip *zip_open_inner(const struct Zip *zip, const struct ZipEntry *entry);
struct Zip *zip_open_memory(const void *data, unsigned int size);
struct Zip *zip_open_nand(unsigned int addr, unsigned int size);
void zip_close(struct Zip *zip);

/* a file piece by piece */
struct ZipFile *zip_file_open_buffered(const struct Zip *zip, const char *name, unsigned int in_size);
struct ZipFile *zip_file_open(const struct Zip *zip, const char *name);
unsigned int zip_file_read_stored(struct ZipFile *f, void *dst, unsigned int len);
unsigned int zip_file_read_packed(struct ZipFile *f, void *dst, unsigned int len);
unsigned int zip_file_read(struct ZipFile *f, void *dst, unsigned int len);
int zip_file_seek(struct ZipFile *f, int offset, int whence);
void zip_file_close(struct ZipFile *f);

/* a whole file */
void *zip_output_alloc(struct ZipOutput *out, unsigned int size);
void zip_output_free(struct ZipOutput *out, void *buffer);
int zip_output_keep(void *data, struct ZipOutput *out, unsigned int len);
int zip_extract_stored(const struct Zip *zip, const struct ZipEntry *entry, struct ZipOutput *out);
int zip_extract_packed(const struct Zip *zip, const struct ZipEntry *entry, struct ZipOutput *out);
int zip_extract(const struct Zip *zip, const struct ZipEntry *entry, struct ZipOutput *out);
int zip_extract_to(const struct Zip *zip, const struct ZipEntry *entry, void *dst, unsigned int size);
void zip_print_error(int err);
unsigned int zip_mem_file_size(const void *zip, unsigned int zip_len, const char *name);
void zip_mem_read_file(const void *zip, unsigned int zip_len, const char *name, void *dst, unsigned int len);

#endif /* ZIP_H */
