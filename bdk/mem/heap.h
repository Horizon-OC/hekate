/*
 * Copyright (c) 2018 naehrwert
 * Copyright (c) 2018-2024 CTCaer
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

#ifndef _HEAP_H_
#define _HEAP_H_

#include <utils/types.h>

typedef struct _hnode
{
	int used;
	u32 size;
	struct _hnode *prev;
	struct _hnode *next;
	u32 align[(32 - 8 - 2 * sizeof(void *)) / 4]; // Keep the header 32 bytes.
} hnode_t;

typedef struct _heap
{
	void *start;
	hnode_t *first;
	hnode_t *last;
} heap_t;

typedef struct
{
	u32 total;
	u32 used;
	u32 nodes_total;
	u32 nodes_used;
} heap_monitor_t;

// size_t, to match the declarations in stdlib.h. It's 8 bytes on AArch64.
typedef __SIZE_TYPE__ heap_size_t;

void heap_init(void *base);
void heap_set(heap_t *heap);
void *malloc(heap_size_t size);
void *calloc(heap_size_t num, heap_size_t size);
void *zalloc(heap_size_t size);
void free(void *buf);
void heap_monitor(heap_monitor_t *mon, bool print_node_stats);

#endif
