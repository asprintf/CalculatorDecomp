#ifndef NUCLEUS_FILE_H
#define NUCLEUS_FILE_H

/* Nucleus FILE 3.1: the calls for files and folders. Unless noted they return 0 or a negative error (file_device.h).
   Paths can start with a drive ("A:\\").

   The NU_ names are those of the overview at https://embedded-os.de/en/nucleus_file.shtml, except that NU_Get_First and
   NU_Get_Next are spelled as in the reference manual and in Ndless. NU_Utime is unconfirmed: no list has it, the name
   comes from what the function does. FILE_ names are ours. */

#include "file_device.h"

/* A task must be a file user for all other calls. */
int NU_Become_File_User(void);
int NU_Release_File_User(void);             /* FS_ERR_IN_USE while it has a current folder */
int NU_Check_File_User(void);               /* 0 or NUF_BAD_USER */

/* files */
int NU_Open(char *path, int flags, int mode);                       /* file or error */
int FILE_Open(char *path, int flags, int mode);                     /* the same */
int NU_Close(int fd);
int NU_Read(int fd, void *dst, int count);                          /* number of bytes or error */
int NU_Write(int fd, const void *src, int count);                   /* number of bytes or error */
int FILE_Write_String(int fd, const char *s);
int NU_Seek(int fd, int offset, int whence);                        /* new position or error */
int NU_Truncate(int fd, int offset);
int NU_Flush(int fd);
int NU_Delete(const char *path);
int NU_Rename(const char *path, const char *new_path);

/* drives and folders */
int NU_Open_Disk(const char *path);         /* makes the root of a drive the current folder there */
int NU_Close_Disk(const char *path);
int NU_Disk_Abort(const char *path);        /* forgets everything that is open on the drive */
int NU_Set_Default_Drive(int drive);        /* 0 = A */
short NU_Get_Default_Drive(void);
int NU_Set_Current_Dir(const char *path);
int NU_Current_Dir(const char *drive, char *path);
int NU_Make_Dir(const char *path);
int NU_Remove_Dir(const char *path);

/* Searches. NU_Done must follow a NU_Get_First that worked. */
int NU_Get_First(struct DirEntry *entry, char *pattern);
int NU_Get_Next(struct DirEntry *entry);
int NU_Done(struct DirEntry *entry);
int FILE_Entry_Get_Drive(struct DirEntry *entry, int *drive);

/* Date: day 0-4, month 5-8, year since 1980 9-15. Time: seconds / 2 0-4, minutes 5-10, hours 11-15. */
enum { FILE_KEEP_TIME = 0xFFFF };           /* for NU_Utime: do not change this one */

int FILE_Check_Date(const unsigned short *date);
int FILE_Check_Time(const unsigned short *time);
int NU_Utime(struct DirEntry *entry, unsigned short access_date, unsigned short access_time, unsigned short update_date,
             unsigned short update_time, unsigned short create_date, unsigned short create_time);

#endif /* NUCLEUS_FILE_H */
