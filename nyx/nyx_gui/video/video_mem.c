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

#include <stdint.h>
#include <string.h>

#include <memory_map.h>

#include "video_mem.h"

#define GRAIN 64

typedef struct _block_t
{
	size_t size;             // Payload bytes.
	struct _block_t *prev;   // The block before this one in memory.
	size_t used;
	uint8_t pad[GRAIN - 3 * sizeof(size_t)];
} block_t;

#define ARENA     ((block_t *)(uintptr_t)FF_ARENA_ADDR)
#define ARENA_END ((uint8_t *)(uintptr_t)FF_ARENA_ADDR + FF_ARENA_SZ)

static size_t in_use;
static int ready;

static block_t *_next(block_t *b)
{
	return (block_t *)((uint8_t *)(b + 1) + b->size);
}

void nyxff_reset(void)
{
	ARENA->size = FF_ARENA_SZ - sizeof(block_t);
	ARENA->prev = NULL;
	ARENA->used = 0;
	in_use = 0;
	ready = 1;
}

static void _split(block_t *b, size_t size)
{
	if (b->size < size + sizeof(block_t) + GRAIN)
		return;

	block_t *rest = (block_t *)((uint8_t *)(b + 1) + size);
	rest->size = b->size - size - sizeof(block_t);
	rest->prev = b;
	rest->used = 0;
	b->size = size;
	if ((uint8_t *)_next(rest) < ARENA_END)
		_next(rest)->prev = rest;
}

void *nyxff_memalign(size_t align, size_t size)
{
	if (!ready)
		nyxff_reset();
	if (align < GRAIN)
		align = GRAIN;
	if (size > FF_ARENA_SZ)
		return NULL;
	size = (size + GRAIN - 1) & ~(size_t)(GRAIN - 1);
	if (!size)
		size = GRAIN;

	for (block_t *b = ARENA; (uint8_t *)b < ARENA_END; b = _next(b))
	{
		if (b->used)
			continue;

		uintptr_t data = (uintptr_t)(b + 1);
		size_t skip = ((data + align - 1) & ~(uintptr_t)(align - 1)) - data;
		if (skip && skip < sizeof(block_t))
			skip += align > sizeof(block_t) ? align : (sizeof(block_t) + align - 1) / align * align;

		if (b->size < skip + size)
			continue;

		if (skip)
		{
			block_t *front = b;
			_split(front, skip - sizeof(block_t));
			b = _next(front);
		}

		_split(b, size);
		b->used = 1;
		in_use += b->size;
		return b + 1;
	}

	return NULL;
}

void *nyxff_malloc(size_t size)
{
	return nyxff_memalign(GRAIN, size);
}

void *nyxff_calloc(size_t count, size_t size)
{
	if (size && count > (size_t)-1 / size)
		return NULL;

	void *p = nyxff_malloc(count * size);
	if (p)
		memset(p, 0, count * size);
	return p;
}

static void _merge_next(block_t *b)
{
	block_t *next = _next(b);
	if ((uint8_t *)next >= ARENA_END || next->used)
		return;

	b->size += sizeof(block_t) + next->size;
	if ((uint8_t *)_next(b) < ARENA_END)
		_next(b)->prev = b;
}

void nyxff_free(void *ptr)
{
	if (!ptr)
		return;

	block_t *b = (block_t *)ptr - 1;
	in_use -= b->size;
	b->used = 0;
	_merge_next(b);
	if (b->prev && !b->prev->used)
		_merge_next(b->prev);
}

void *nyxff_realloc(void *ptr, size_t size)
{
	if (!ptr)
		return nyxff_malloc(size);

	size_t old = ((block_t *)ptr - 1)->size;
	if (old >= size)
		return ptr;

	void *p = nyxff_malloc(size);
	if (p)
	{
		memcpy(p, ptr, old);
		nyxff_free(ptr);
	}
	return p;
}

size_t nyxff_used(void)
{
	return in_use;
}
