/*
 * Copyright (c) 2026 Souldbminer
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <errno.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>

#include "ftpsrv_vfs.h"

static int _check(FRESULT res)
{
	switch (res)
	{
	case FR_OK:       return 0;
	case FR_NO_FILE:
	case FR_NO_PATH:  errno = ENOENT; break;
	case FR_EXIST:    errno = EEXIST; break;
	case FR_DENIED:   errno = EACCES; break;
	default:          errno = EIO;    break;
	}

	return -1;
}

static time_t _time(WORD date, WORD time)
{
	int y = 1980 + (date >> 9), m = (date >> 5) & 0xF, d = date & 0x1F;
	if (m < 1 || m > 12)
		m = 1;
	if (!d)
		d = 1;

	// Days since 1970 of a civil date.
	y -= m <= 2;
	long era = y / 400;
	unsigned yoe = y - era * 400;
	unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	long days = era * 146097 + (long)doe - 719468;

	return (time_t)days * 86400 + (time >> 11) * 3600 + ((time >> 5) & 0x3F) * 60 + (time & 0x1F) * 2;
}

static void _fill(struct stat *st, const FILINFO *info)
{
	memset(st, 0, sizeof(*st));
	st->st_nlink = 1;
	st->st_mode  = info->fattrib & AM_DIR ? S_IFDIR | 0755 : S_IFREG | 0644;
	st->st_size  = info->fsize;
	st->st_mtime = _time(info->fdate, info->ftime);
}

int ftp_vfs_open(struct FtpVfsFile *f, const char *path, enum FtpVfsOpenMode mode)
{
	BYTE flags = FA_READ;
	if (mode == FtpVfsOpenMode_WRITE)
		flags = FA_WRITE | FA_CREATE_ALWAYS;
	else if (mode == FtpVfsOpenMode_APPEND)
		flags = FA_WRITE | FA_OPEN_APPEND;

	if (_check(f_open(&f->fp, path, flags)))
		return -1;
	f->open = 1;

	return 0;
}

int ftp_vfs_read(struct FtpVfsFile *f, void *buf, size_t size)
{
	UINT done = 0;
	if (_check(f_read(&f->fp, buf, size, &done)))
		return -1;
	return done;
}

int ftp_vfs_write(struct FtpVfsFile *f, const void *buf, size_t size)
{
	UINT done = 0;
	if (_check(f_write(&f->fp, buf, size, &done)))
		return -1;
	if (done != size)
	{
		errno = ENOSPC;
		return -1;
	}
	return done;
}

int ftp_vfs_seek(struct FtpVfsFile *f, const void *buf, size_t size, size_t off)
{
	return _check(f_lseek(&f->fp, off));
}

int ftp_vfs_close(struct FtpVfsFile *f)
{
	if (!f->open)
		return 0;
	f->open = 0;
	return _check(f_close(&f->fp));
}

int ftp_vfs_isfile_open(struct FtpVfsFile *f)
{
	return f->open;
}

int ftp_vfs_opendir(struct FtpVfsDir *f, const char *path)
{
	if (_check(f_opendir(&f->dir, path)))
		return -1;
	f->open = 1;

	return 0;
}

const char *ftp_vfs_readdir(struct FtpVfsDir *f, struct FtpVfsDirEntry *entry)
{
	if (f_readdir(&f->dir, &entry->info) || !entry->info.fname[0])
		return NULL;
	return entry->info.fname;
}

int ftp_vfs_dirlstat(struct FtpVfsDir *f, const struct FtpVfsDirEntry *entry, const char *path, struct stat *st)
{
	_fill(st, &entry->info);
	return 0;
}

int ftp_vfs_closedir(struct FtpVfsDir *f)
{
	if (!f->open)
		return 0;
	f->open = 0;
	return _check(f_closedir(&f->dir));
}

int ftp_vfs_isdir_open(struct FtpVfsDir *f)
{
	return f->open;
}

int ftp_vfs_stat(const char *path, struct stat *st)
{
	// FatFs has no entry for the root.
	if (!strcmp(path, "/"))
	{
		memset(st, 0, sizeof(*st));
		st->st_nlink = 1;
		st->st_mode  = S_IFDIR | 0755;
		return 0;
	}

	FILINFO info;
	if (_check(f_stat(path, &info)))
		return -1;
	_fill(st, &info);

	return 0;
}

int ftp_vfs_lstat(const char *path, struct stat *st)
{
	return ftp_vfs_stat(path, st);
}

int ftp_vfs_mkdir(const char *path)                      { return _check(f_mkdir(path)); }
int ftp_vfs_unlink(const char *path)                     { return _check(f_unlink(path)); }
int ftp_vfs_rmdir(const char *path)                      { return _check(f_unlink(path)); }
int ftp_vfs_rename(const char *src, const char *dst)     { return _check(f_rename(src, dst)); }
int ftp_vfs_readlink(const char *path, char *buf, size_t buflen) { return -1; }

const char *ftp_vfs_getpwuid(const struct stat *st) { return "nyx"; }
const char *ftp_vfs_getgrgid(const struct stat *st) { return "nyx"; }
