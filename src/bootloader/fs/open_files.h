#ifndef OPEN_FILES_H
#define OPEN_FILES_H

/* Files that are open in ZIPFS and LOGFS. */

#define OPEN_FILES_MAX 10

struct FileBuffer {
    unsigned int page;              /* +0x00: of the file */
    unsigned int start;             /* +0x04: of the data in the file (reading) or in the buffer (writing) */
    unsigned int len;               /* +0x08 */
    unsigned char *data;            /* +0x0C */
    unsigned int size;              /* +0x10 */
};

struct OpenFile {
    unsigned short dev;             /* +0x00 */
    void *file;                     /* +0x04: the file system's own data */
    int pos;                        /* +0x08 */
    unsigned int size;              /* +0x0C */
    struct FileBuffer read;         /* +0x10 */
    struct FileBuffer write;        /* +0x24 */
};

int open_file_number_ok(unsigned int fd);
int open_files_init(void);
void open_files_set_buffer_sizes(unsigned int read_size, unsigned int write_size);
struct OpenFile *open_file_get(unsigned int fd);
unsigned int open_file_seek_number(unsigned int fd, int offset, int whence);
void open_file_free(unsigned int fd);
void open_files_free_all(void);
int open_file_alloc_buffers(unsigned int fd);
int open_file_add(unsigned short dev, void *file, unsigned int size);

#endif /* OPEN_FILES_H */
