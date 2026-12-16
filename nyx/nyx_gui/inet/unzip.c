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

#include <stdlib.h>
#include <string.h>

#include <bdk.h>
#include <libs/fatfs/ff.h>

#include "unzip.h"
#include <miniz.h>

#define PATH_MAX_LEN 256

enum
{
	E_SKIP,    // A directory, or a file of the user's that stays.
	E_STAGED,  // Extracted as .new.
	E_REPLACED,// In place, with the previous file as .old.
	E_ADDED    // In place, there was no previous file.
};

// miniz wants a realloc, which the heap doesn't have.
static void *_alloc(void *opaque, size_t items, size_t size)
{
	u8 *p = malloc(items * size + 16);
	if (!p)
		return NULL;
	*(size_t *)p = items * size;
	return p + 16;
}

static void _free(void *opaque, void *address)
{
	if (address)
		free((u8 *)address - 16);
}

static void *_realloc(void *opaque, void *address, size_t items, size_t size)
{
	void *p = _alloc(opaque, items, size);
	if (p && address)
	{
		memcpy(p, address, MIN(*(size_t *)((u8 *)address - 16), items * size));
		_free(opaque, address);
	}
	return p;
}

static size_t _read(void *opaque, mz_uint64 offset, void *buf, size_t n)
{
	FIL *fp = opaque;
	UINT br = 0;

	if (f_tell(fp) != offset && f_lseek(fp, offset))
		return 0;
	if (f_read(fp, buf, n, &br))
		return 0;

	return br;
}

typedef struct
{
	FIL fp;
	u32 done, total;
	bool cancelled;
	unzip_progress_t progress;
} out_t;

static size_t _write(void *opaque, mz_uint64 offset, const void *buf, size_t n)
{
	out_t *out = opaque;
	UINT bw = 0;

	if (f_write(&out->fp, buf, n, &bw) || bw != n)
		return 0;

	out->done += n;
	if (!out->progress(out->done, out->total, true))
	{
		out->cancelled = true;
		return 0;
	}

	return n;
}

static char _lower(char c)
{
	return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static bool _starts(const char *s, const char *prefix)
{
	while (*prefix)
		if (_lower(*s++) != *prefix++)
			return false;
	return true;
}

static bool _safe(const char *path)
{
	u32 len = strlen(path);
	if (!len || len > PATH_MAX_LEN - 8 || path[0] == '/' || strchr(path, '\\') || strchr(path, ':'))
		return false;

	for (const char *p = path; p; p = strchr(p, '/'))
	{
		if (*p == '/')
			p++;
		if (p[0] == '.' && (!p[1] || p[1] == '/' || (p[1] == '.' && (!p[2] || p[2] == '/'))))
			return false;
	}

	return true;
}

// Settings the user may have changed.
static bool _keep(const char *path)
{
	u32 len = strlen(path);
	if (len > 4 && path[len - 4] == '.' && _starts(path + len - 3, "ini"))
		return true;

	return _starts(path, "config/") || _starts(path, "atmosphere/config/");
}

static bool _exists(const char *path)
{
	FILINFO info;
	return f_stat(path, &info) == FR_OK;
}

static void _make_parents(char *path)
{
	for (char *p = strchr(path, '/'); p; p = strchr(p + 1, '/'))
	{
		*p = 0;
		f_mkdir(path);
		*p = '/';
	}
}

static void _suffixed(char *out, const char *path, const char *suffix)
{
	strcpy(out, path);
	strcat(out, suffix);
}

static void _remove(const char *path)
{
	f_chmod(path, 0, AM_RDO);
	f_unlink(path);
}

static const char *_stage(mz_zip_archive *zip, u8 *state, u32 count, out_t *out)
{
	char path[PATH_MAX_LEN], tmp[PATH_MAX_LEN];
	mz_zip_archive_file_stat st;

	// Look at all of it before writing any of it.
	for (u32 i = 0; i < count; i++)
	{
		if (!mz_zip_reader_file_stat(zip, i, &st))
			return "the zip is damaged";
		if (st.m_is_directory)
			continue;
		if (strlen(st.m_filename) >= PATH_MAX_LEN - 8 || !_safe(st.m_filename))
			return "the zip has an unsafe file name";
		if (!st.m_is_supported)
			return "the zip uses an unsupported format";
		out->total += st.m_uncomp_size;
	}

	for (u32 i = 0; i < count; i++)
	{
		mz_zip_reader_file_stat(zip, i, &st);
		if (st.m_is_directory)
			continue;

		strcpy(path, st.m_filename);
		if (_keep(path) && _exists(path))
		{
			out->done += st.m_uncomp_size;
			continue;
		}

		_make_parents(path);
		_suffixed(tmp, path, ".new");
		if (f_open(&out->fp, tmp, FA_CREATE_ALWAYS | FA_WRITE))
			return "could not create a file on the SD card";
		state[i] = E_STAGED;

		bool ok = mz_zip_reader_extract_to_callback(zip, i, _write, out, 0);
		if (f_close(&out->fp))
			ok = false;
		if (out->cancelled)
			return "cancelled, nothing was changed";
		if (!ok)
			return "could not extract (bad zip or full SD card), nothing was changed";
	}

	return NULL;
}

static const char *_swap(mz_zip_archive *zip, u8 *state, u32 count, out_t *out)
{
	char path[PATH_MAX_LEN], tmp[PATH_MAX_LEN], old[PATH_MAX_LEN];
	mz_zip_archive_file_stat st;

	for (u32 i = 0; i < count; i++)
	{
		if (state[i] != E_STAGED)
			continue;
		mz_zip_reader_file_stat(zip, i, &st);
		strcpy(path, st.m_filename);
		_suffixed(tmp, path, ".new");
		_suffixed(old, path, ".old");

		bool had = _exists(path);
		if (had)
		{
			_remove(old);
			if (f_rename(path, old))
				return "could not replace a file";
		}
		if (f_rename(tmp, path))
		{
			if (had)
				f_rename(old, path);
			return "could not replace a file";
		}
		state[i] = had ? E_REPLACED : E_ADDED;
		out->progress(i + 1, count, false);
	}

	return NULL;
}

static void _finish(mz_zip_archive *zip, u8 *state, u32 count, bool ok)
{
	char tmp[PATH_MAX_LEN];
	mz_zip_archive_file_stat st;

	for (u32 i = count; i--; )
	{
		if (state[i] == E_SKIP)
			continue;
		mz_zip_reader_file_stat(zip, i, &st);
		const char *path = st.m_filename;

		if (ok)
		{
			if (state[i] == E_REPLACED)
			{
				_suffixed(tmp, path, ".old");
				_remove(tmp);
			}
			continue;
		}

		if (state[i] == E_STAGED)
		{
			_suffixed(tmp, path, ".new");
			_remove(tmp);
		}
		else
		{
			_remove(path);
			if (state[i] == E_REPLACED)
			{
				_suffixed(tmp, path, ".old");
				f_rename(tmp, path);
			}
		}
	}
}

const char *unzip_install(const char *zip_path, unzip_progress_t progress)
{
	FIL in;
	if (f_open(&in, zip_path, FA_READ))
		return "could not open the zip";

	mz_zip_archive zip;
	memset(&zip, 0, sizeof(zip));
	zip.m_pAlloc     = _alloc;
	zip.m_pFree      = _free;
	zip.m_pRealloc   = _realloc;
	zip.m_pRead      = _read;
	zip.m_pIO_opaque = &in;

	if (!mz_zip_reader_init(&zip, f_size(&in), 0))
	{
		f_close(&in);
		return "the zip is damaged";
	}

	u32 count = mz_zip_reader_get_num_files(&zip);
	u8 *state = malloc(count + 1);
	memset(state, E_SKIP, count + 1);

	out_t out;
	memset(&out, 0, sizeof(out));
	out.progress = progress;

	const char *err = _stage(&zip, state, count, &out);
	if (!err)
		err = _swap(&zip, state, count, &out);
	_finish(&zip, state, count, !err);

	free(state);
	mz_zip_reader_end(&zip);
	f_close(&in);

	return err;
}
