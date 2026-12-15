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
#include <fcntl.h>
#include <stddef.h>
#include <sys/lock.h>
#include <sys/reent.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/types.h>
#include <time.h>

#include <soc/timer.h>

struct _reent *__getreent(void)
{
	static struct _reent reent;
	static int ready;

	if (!ready)
	{
		_REENT_INIT_PTR(&reent);
		ready = 1;
	}
	return &reent;
}

void __libc_lock_acquire(_LOCK_T *lock) {}
void __libc_lock_release(_LOCK_T *lock) {}
void __libc_lock_acquire_recursive(_LOCK_RECURSIVE_T *lock) {}
void __libc_lock_release_recursive(_LOCK_RECURSIVE_T *lock) {}

static int _fail(struct _reent *r, int err)
{
	r->_errno = err;
	return -1;
}

int _open_r(struct _reent *r, const char *path, int flags, int mode) { return _fail(r, ENOSYS); }
int _close_r(struct _reent *r, int fd)                               { return _fail(r, ENOSYS); }
_ssize_t _read_r(struct _reent *r, int fd, void *buf, size_t n)      { return _fail(r, ENOSYS); }
_ssize_t _write_r(struct _reent *r, int fd, const void *buf, size_t n) { return n; }
_off_t _lseek_r(struct _reent *r, int fd, _off_t offset, int whence) { return _fail(r, ENOSYS); }
int _fstat_r(struct _reent *r, int fd, struct stat *st)              { return _fail(r, ENOSYS); }
int _isatty_r(struct _reent *r, int fd)                              { return 0; }
clock_t _times_r(struct _reent *r, struct tms *buf)                  { return _fail(r, ENOSYS); }

void *_sbrk_r(struct _reent *r, ptrdiff_t incr)
{
	static unsigned char heap[0x10000] __attribute__((aligned(16)));
	static ptrdiff_t top;

	if (top + incr > (ptrdiff_t)sizeof(heap) || top + incr < 0)
	{
		r->_errno = ENOMEM;
		return (void *)-1;
	}

	void *p = heap + top;
	top += incr;
	return p;
}

int _gettimeofday_r(struct _reent *r, struct timeval *tv, void *tz)
{
	u32 us = get_tmr_us();
	tv->tv_sec  = us / 1000000;
	tv->tv_usec = us % 1000000;
	return 0;
}

int clock_gettime(clockid_t id, struct timespec *ts)
{
	u32 us = get_tmr_us();
	ts->tv_sec  = us / 1000000;
	ts->tv_nsec = (us % 1000000) * 1000;
	return 0;
}

int nanosleep(const struct timespec *req, struct timespec *rem)
{
	usleep(req->tv_sec * 1000000 + req->tv_nsec / 1000);
	return 0;
}
