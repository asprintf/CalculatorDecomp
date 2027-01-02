/* CFLAGS: -Os -fstack-protector */
/* Paths of files, with / or \ between the folders. */

#include "fs_path.h"
#include "libc.h"
#include "str_funcs.h"

/* change \ to / and remove the drive letter. */
void path_to_slashes(char *path)
{
    char second = path[1];

    while (*path) {
        if (second == ':')
            *path = path[2];
        if (*path == '\\')
            *path = '/';
        path++;
    }
}

void path_to_backslashes(char *path)
{
    int i;

    for (i = 0; path[i]; i++) {
        if (path[i] == '/')
            path[i] = '\\';
    }
}

/* which separator comes first. */
int path_separator_kind(const char *path)
{
    int i;

    for (i = 0; path[i]; i++) {
        if (path[i] == '/')
            return PATH_SLASHES;
        if (path[i] == '\\')
            return PATH_BACKSLASHES;
    }
    return PATH_NO_SEPARATOR;
}

int path_separator(const char *path)
{
    return path_separator_kind(path) == PATH_BACKSLASHES ? '\\' : '/';
}

/* the folders of a path, with the separator at the end. */
void path_get_dir(const char *path, char *dir)
{
    const char *end;
    int len;

    if (!path)
        return;
    if (!dir)
        return;
    end = strrchr(path, path_separator(path));
    if (end)
        end++;
    else
        end = path;
    len = end - path;
    if (len) {
        memcpy(dir, path, len);
        dir[len] = 0;
    } else {
        *dir = 0;
    }
}

/* the path without its folders. */
void path_get_name(const char *path, char *name)
{
    const char *start;

    if (!path)
        return;
    if (!name)
        return;
    start = strrchr(path, path_separator(path));
    if (start)
        start++;
    else
        start = path;
    strcpy(name, start);
}

/* split a file's name at the dot; name has room for 8 characters and stays empty if that is not enough. */
void path_split_name(const char *path, char *name, char *ext)
{
    const char *start, *dot;
    unsigned int len;

    if (!path)
        return;
    if (!name)
        return;
    if (!ext)
        return;
    memset(ext, 0, 4);
    memset(name, 0, 9);
    start = strrchr(path, path_separator(path));
    if (start)
        start++;
    dot = strrchr(path, '.');
    if (dot) {
        strncpy(ext, dot + 1, 4);
        if (start) {
            len = dot - start;
        } else {
            len = dot - path;
            start = path;
        }
    } else {
        if (start) {
            len = strlen(start);
        } else {
            len = strlen(path);
            start = path;
        }
    }
    if ((unsigned int)len <= 8) {
        memcpy(name, start, len);
        name[8] = 0;
    }
}

/* returns the drive letter, or 0 if there is none; rest gets the path behind it. */
char path_split_drive(const char *path, char *rest)
{
    const char *from = path;
    char drive = 0;

    if (path && strlen(path) > 1) {
        if (path[1] == ':') {
            drive = *from;
            from += 2;
        }
        if (rest)
            strcpy(rest, from);
    }
    return drive;
}

/* put a path behind a folder and follow its ./ and ../ parts. */
signed char path_join(const char *dir, const char *path, char *out)
{
    char *rel, *base, *in, *end;

    if (!dir)
        return -1;
    if (!path)
        return -1;
    if (!out)
        return -1;
    if (!*dir || !*path)
        return -1;
    rel = malloc(strlen(path) + 1);
    base = malloc(strlen(dir) + 1);
    strcpy(rel, path);
    strcpy(base, dir);
    path_to_slashes(rel);
    path_to_slashes(base);
    in = rel;
    end = out;
    if (*rel != '/') {
        strcpy(out, base);
        end = out + strlen(base);
        if (strncmp(rel, "./", 2) == 0)
            in = rel + 2;
    }
    for (; *in; in++) {
        if (strncmp(in, "./", 2) == 0) {
            in++;
        } else if (strncmp(in, "../", 3) == 0) {
            in += 2;
            if (end[-1] == '/')
                end -= 2;
            while (end >= out) {
                if (*end == '/') {
                    end++;
                    break;
                }
                end--;
            }
            if (end < out) {
                end = out;
                if (*out == '/')
                    end++;
            }
        } else {
            *end++ = *in;
        }
    }
    if (end >= out)
        *end = 0;
    free(rel);
    if (base)
        free(base);
    return 0;
}

signed char path_join_slashes(const char *dir, const char *path, char *out)
{
    signed char ret = path_join(dir, path, out);

    path_to_slashes(out);
    return ret;
}

signed char path_join_backslashes(const char *dir, const char *path, char *out)
{
    signed char ret = path_join(dir, path, out);

    path_to_backslashes(out);
    return ret;
}
