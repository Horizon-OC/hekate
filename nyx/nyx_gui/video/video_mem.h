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

#ifndef _VIDEO_MEM_H_
#define _VIDEO_MEM_H_

#include <stddef.h>

// Frees everything.
void nyxff_reset(void);
void *nyxff_malloc(size_t size);
void *nyxff_calloc(size_t count, size_t size);
void *nyxff_realloc(void *ptr, size_t size);
void *nyxff_memalign(size_t align, size_t size);
void nyxff_free(void *ptr);
size_t nyxff_used(void);

#endif
