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

/* HTTPS GET: TLS 1.2 through mbedTLS, verified against Mozilla's roots. */

#ifndef HTTPS_H
#define HTTPS_H

#include "inet.h"

// Gets the body in pieces. total is 0 when the server didn't say. False stops.
typedef bool (*https_sink_t)(void *ctx, const u8 *data, u32 len, u32 total);

// Follows redirects. NULL once the whole body went to sink, otherwise why not.
const char *https_get(const char *url, https_sink_t sink, void *ctx, inet_idle_t idle);

#endif
