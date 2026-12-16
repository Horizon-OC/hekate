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

// Runs ftpsrv (thirdparty/ftpsrv) over lwIP and FatFs.

#include <time.h>
#include <sys/time.h>

#include <bdk.h>

#include "ftp.h"
#include "inet.h"

#include <ftpsrv.h>

static bool _running;

// The clocks ftpsrv asks for. It only compares them.
int gettimeofday(struct timeval *tv, void *tz)
{
	u32 ms = get_tmr_ms();
	tv->tv_sec  = ms / 1000;
	tv->tv_usec = ms % 1000 * 1000;

	return 0;
}

time_t time(time_t *out)
{
	time_t now = get_tmr_s();
	if (out)
		*out = now;

	return now;
}

const char *ftp_start(void)
{
	ftp_stop();

	if (!inet_up())
		return "Not connected to Wi-Fi";

	static const struct FtpSrvConfig cfg = { .port = FTP_PORT, .anon = true };
	if (ftpsrv_init(&cfg))
	{
		ftpsrv_exit();
		return "Could not open the port";
	}
	_running = true;

	return NULL;
}

void ftp_poll(void)
{
	if (!_running)
		return;

	// Several rounds, as the GUI only gets here once a frame.
	u32 start = get_tmr_ms();
	do
	{
		if (ftpsrv_loop(0) != FTP_API_LOOP_ERROR_OK)
		{
			ftp_start();
			return;
		}
	} while (get_tmr_ms() - start < 15);
}

void ftp_stop(void)
{
	if (_running)
		ftpsrv_exit();
	_running = false;
}
