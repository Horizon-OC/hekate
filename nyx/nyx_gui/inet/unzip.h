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

/* Installs a release zip over the SD card, all of it or none of it. */

#ifndef UNZIP_H
#define UNZIP_H

#include <utils/types.h>

// Called as it goes. False cancels, which is only heeded while can_cancel is set.
typedef bool (*unzip_progress_t)(u32 done, u32 total, bool can_cancel);

// The SD card must be mounted. NULL once installed, otherwise why not.
const char *unzip_install(const char *zip_path, unzip_progress_t progress);

#endif
