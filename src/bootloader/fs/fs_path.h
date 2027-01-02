#ifndef FS_PATH_H
#define FS_PATH_H

/* Paths of files, with / or \ between the folders. */

enum { PATH_BACKSLASHES, PATH_SLASHES, PATH_NO_SEPARATOR };

void path_to_slashes(char *path);
void path_to_backslashes(char *path);
int path_separator_kind(const char *path);
int path_separator(const char *path);
void path_get_dir(const char *path, char *dir);
void path_get_name(const char *path, char *name);
void path_split_name(const char *path, char *name, char *ext);
char path_split_drive(const char *path, char *rest);
signed char path_join(const char *dir, const char *path, char *out);
signed char path_join_slashes(const char *dir, const char *path, char *out);
signed char path_join_backslashes(const char *dir, const char *path, char *out);

#endif /* FS_PATH_H */
