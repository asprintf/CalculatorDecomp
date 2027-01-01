#ifndef VERSION_H
#define VERSION_H

/* Version and banner text of each image. tools/build.py defines BOOTLOADER for the boot loader. */
#ifdef BOOTLOADER
#define VER_MAJOR      6
#define VER_MINOR      20
#define VER_MAJOR_STR  "6"
#define VER_MINOR_STR  "20"
#define VER_BUILD_STR  "7"
#define VER_BUILD_DATE "Build: 2023/10/20, 13:41:51"
#define VER_COPYRIGHT  "Copyright (c) 2006-2023 Texas Instruments Incorporated"
#define VER_STAGE      "Boot Loader Stage  "
#else
#define VER_MAJOR      5
#define VER_MINOR      0
#define VER_MAJOR_STR  "5"
#define VER_MINOR_STR  "00"
#define VER_BUILD_STR  "42"
#define VER_BUILD_DATE "Build: 2018/3/2, 14:16:20"
#define VER_COPYRIGHT  "Copyright (c) 2006-2018 Texas Instruments Incorporated"
#define VER_STAGE      "Boot ROM Stage  "
#endif

#endif
