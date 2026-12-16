// ftpsrv's filesystem interface, on FatFs.
#ifndef _FTP_VFS_FATFS_H_
#define _FTP_VFS_FATFS_H_

#include <libs/fatfs/ff.h>

#ifndef ALLPERMS
#define ALLPERMS 07777
#endif
#ifndef S_IFSOCK
#define S_IFSOCK 0140000
#endif

struct FtpVfsFile
{
	FIL fp;
	int open;
};

struct FtpVfsDir
{
	DIR dir;
	int open;
};

struct FtpVfsDirEntry
{
	FILINFO info;
};

#endif
