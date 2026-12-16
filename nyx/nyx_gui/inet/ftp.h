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

#ifndef _FTP_H_
#define _FTP_H_

#include <utils/types.h>

#define FTP_PORT 5000

// Serves the SD card, which must stay mounted until ftp_stop().
// Passive mode only. Returns NULL or what went wrong.
const char *ftp_start(void);
void ftp_poll(void);
void ftp_stop(void);

#endif
