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

#include <arm_neon.h>
#include <string.h>

#include <dav1d/dav1d.h>

#include <memory_map.h>
#include <soc/clock.h>
#include <soc/pmc.h>
#include <soc/t210.h>
#include <soc/timer.h>
#include <utils/util.h>

#include "cpu1.h"

#define WORKERS         2 // CPU2 and CPU3.
#define CORES           (1 + WORKERS)
#define RESET_BITS(n)   (BIT(n) | BIT(12 + (n)) | BIT(16 + (n))) // CPU, debug and core reset.
#define IVF_HDR_SZ      32
#define IVF_FRAME_HDR   12

typedef struct _worker_t
{
	void *(*volatile fn)(void *);
	void *volatile arg;
	volatile u32 done;
} worker_t;

typedef struct _cpu1_shared_t
{
	volatile u32 alive[CORES];
	volatile u32 quit;
	volatile u32 stopped[CORES];
	volatile u32 workers_exit;
	worker_t worker[WORKERS];
	volatile u32 pool_lock;
	volatile u32 failed;
	volatile u32 head;
	volatile u32 tail;
	const u8 *volatile ivf;
	volatile u32 size;
} cpu1_shared_t;

static cpu1_shared_t cpu1;
static bool cpu1_powered = false;

u32 cpu1_ttbr0 __attribute__((aligned(64)));

extern u8 _start[];
void __attribute__((noreturn)) cpu1_offline(); // cpu0_start.S
void nyxdec_wait();

static inline void _dmb() { __asm__ volatile("dmb ish" ::: "memory"); }
static inline void _dsb() { __asm__ volatile("dsb sy" ::: "memory"); }
static inline void _sev() { __asm__ volatile("sev" ::: "memory"); }
static inline void _wfe() { __asm__ volatile("wfe" ::: "memory"); }


#define POOL_ALIGN 64

typedef struct _block_t
{
	u32 size; // Payload bytes.
	u32 used;
	struct _block_t *prev;
	u8 pad[POOL_ALIGN - 12];
} block_t;

static block_t *_next_block(block_t *b)
{
	return (block_t *)((u8 *)(b + 1) + b->size);
}

#define POOL_END ((block_t *)(WP_ARENA_ADDR + WP_ARENA_SZ))

static void _pool_reset()
{
	block_t *b = (block_t *)WP_ARENA_ADDR;
	b->size = WP_ARENA_SZ - sizeof(block_t);
	b->used = 0;
	b->prev = NULL;
}

static void _lock()
{
	while (__atomic_exchange_n(&cpu1.pool_lock, 1, __ATOMIC_ACQUIRE))
		nyxdec_wait();
}

static void _unlock()
{
	__atomic_store_n(&cpu1.pool_lock, 0, __ATOMIC_RELEASE);
	_dsb();
	_sev();
}

static void *_pool_alloc(size_t size)
{
	size = ALIGN(size ? size : 1, POOL_ALIGN);

	for (block_t *b = (block_t *)WP_ARENA_ADDR; b < POOL_END; b = _next_block(b))
	{
		if (b->used || b->size < size)
			continue;

		if (b->size - size > sizeof(block_t))
		{
			block_t *rest = (block_t *)((u8 *)(b + 1) + size);
			rest->size = b->size - size - sizeof(block_t);
			rest->used = 0;
			rest->prev = b;
			b->size = size;
			if (_next_block(rest) < POOL_END)
				_next_block(rest)->prev = rest;
		}

		b->used = 1;
		return b + 1;
	}

	return NULL;
}

void *nyxdec_malloc(size_t size)
{
	_lock();
	void *p = _pool_alloc(size);
	_unlock();
	return p;
}

static void _merge_next(block_t *b)
{
	block_t *next = _next_block(b);
	if (next >= POOL_END || next->used)
		return;

	b->size += sizeof(block_t) + next->size;
	if (_next_block(b) < POOL_END)
		_next_block(b)->prev = b;
}

void nyxdec_free(void *ptr)
{
	if (!ptr)
		return;

	_lock();
	block_t *b = (block_t *)ptr - 1;
	b->used = 0;
	_merge_next(b);
	if (b->prev && !b->prev->used)
		_merge_next(b->prev);
	_unlock();
}

void *nyxdec_memalign(size_t align, size_t size)
{
	return align <= POOL_ALIGN ? nyxdec_malloc(size) : NULL;
}

void *nyxdec_calloc(size_t count, size_t size)
{
	void *p = nyxdec_malloc(count * size);
	if (p)
		memset(p, 0, count * size);
	return p;
}

void *nyxdec_realloc(void *ptr, size_t size)
{
	if (!ptr)
		return nyxdec_malloc(size);

	u32 old = ((block_t *)ptr - 1)->size;
	if (old >= size)
		return ptr;

	void *p = nyxdec_malloc(size);
	if (p)
	{
		memcpy(p, ptr, old);
		nyxdec_free(ptr);
	}
	return p;
}

int nyxdec_thread_create(int *thread, void *(*fn)(void *), void *arg)
{
	for (u32 i = 0; i < WORKERS; i++)
	{
		worker_t *w = &cpu1.worker[i];
		if (w->fn)
			continue;

		w->arg = arg;
		w->done = 0;
		_dmb();
		w->fn = fn;
		*thread = i;
		_dsb();
		_sev();
		return 0;
	}

	return 1;
}

void nyxdec_thread_join(int thread)
{
	while (!cpu1.worker[thread].done)
		nyxdec_wait();
	cpu1.worker[thread].fn = NULL;
}

static void _worker(worker_t *w)
{
	while (!cpu1.workers_exit)
	{
		if (!w->fn || w->done)
		{
			nyxdec_wait();
			continue;
		}

		_dmb();
		w->fn(w->arg);
		w->done = 1;
		_dsb();
		_sev();
	}
}

int *__errno()
{
	static int value;
	return &value;
}

static u32 _core()
{
	u32 mpidr;
	__asm__ volatile("mrc p15, 0, %0, c0, c0, 5" : "=r"(mpidr));
	return mpidr & 3;
}

static void __attribute__((noreturn)) _core_stop()
{
	cpu1.stopped[_core() - 1] = 1;
	__asm__ volatile("dsb sy" ::: "memory");
	cpu1_offline();
}

void __attribute__((noreturn)) abort()
{
	cpu1.failed = 1;
	_core_stop();
}

void nyxdec_wait()
{
	if (cpu1.quit)
		_core_stop();
	_wfe();
}

static void _convert(const Dav1dPicture *pic, u8 *out)
{
	for (u32 row = 0; row < CPU1_FRAME_H; row++)
	{
		const u8 *y_src = (const u8 *)pic->data[0] + row * pic->stride[0];
		const u8 *u_src = (const u8 *)pic->data[1] + (row / 2) * pic->stride[1];
		const u8 *v_src = (const u8 *)pic->data[2] + (row / 2) * pic->stride[1];
		u8 *dst = out + row * CPU1_FRAME_W * 4;

		for (u32 x = 0; x < CPU1_FRAME_W; x += 16, dst += 64)
		{
			uint8x16_t y = vld1q_u8(y_src + x);
			int16x8_t u = vreinterpretq_s16_u16(vsubl_u8(vld1_u8(u_src + x / 2), vdup_n_u8(128)));
			int16x8_t v = vreinterpretq_s16_u16(vsubl_u8(vld1_u8(v_src + x / 2), vdup_n_u8(128)));

			int16x8x2_t r_c = vzipq_s16(vmulq_n_s16(v, 115), vmulq_n_s16(v, 115));
			int16x8_t g_uv = vmlaq_n_s16(vmulq_n_s16(u, -14), v, -34);
			int16x8x2_t g_c = vzipq_s16(g_uv, g_uv);
			int16x8x2_t b_c = vzipq_s16(vmulq_n_s16(u, 135), vmulq_n_s16(u, 135));

			for (u32 half = 0; half < 2; half++)
			{
				uint8x8_t y8 = half ? vget_high_u8(y) : vget_low_u8(y);
				int16x8_t luma = vmulq_n_s16(vreinterpretq_s16_u16(vsubl_u8(y8, vdup_n_u8(16))), 74);

				uint8x8x4_t px;
				px.val[0] = vqshrun_n_s16(vqaddq_s16(luma, b_c.val[half]), 6);
				px.val[1] = vqshrun_n_s16(vqaddq_s16(luma, g_c.val[half]), 6);
				px.val[2] = vqshrun_n_s16(vqaddq_s16(luma, r_c.val[half]), 6);
				px.val[3] = vdup_n_u8(0xFF);
				vst4_u8(dst + half * 32, px);
			}
		}
	}
}

static u8 *_slot(u32 seq)
{
	return (u8 *)WP_FRAMES_ADDR + (seq % CPU1_FRAME_SLOTS) * CPU1_FRAME_SZ;
}

static void _noop_free(const uint8_t *data, void *cookie) {}

static bool _next_packet(u32 *pos, Dav1dData *data)
{
	for (u32 attempt = 0; attempt < 2; attempt++)
	{
		if (*pos + IVF_FRAME_HDR <= cpu1.size)
		{
			const u8 *p = cpu1.ivf + *pos;
			u32 size = p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24;

			if (size && size <= cpu1.size - *pos - IVF_FRAME_HDR)
			{
				*pos += IVF_FRAME_HDR + size;
				return !dav1d_data_wrap(data, p + IVF_FRAME_HDR, size, _noop_free, NULL);
			}
		}

		*pos = IVF_HDR_SZ;
	}

	return false;
}

static void _decode()
{
	Dav1dSettings settings;
	dav1d_default_settings(&settings);
	settings.n_threads = WORKERS;
	settings.max_frame_delay = WORKERS; // Frames decode in parallel.
	settings.apply_grain = 0;
	settings.logger.callback = NULL;

	Dav1dContext *ctx;
	if (dav1d_open(&ctx, &settings))
	{
		cpu1.failed = 1;
		return;
	}

	Dav1dData data = { 0 };
	u32 pos = IVF_HDR_SZ;
	u32 starved = 0;

	while (!cpu1.quit)
	{
		if (cpu1.head - cpu1.tail >= CPU1_FRAME_SLOTS)
		{
			nyxdec_wait();
			continue;
		}

		if (!data.sz && !_next_packet(&pos, &data))
			break;

		int res = dav1d_send_data(ctx, &data);
		if (res && res != DAV1D_ERR(EAGAIN))
			break;

		Dav1dPicture pic = { 0 };
		res = dav1d_get_picture(ctx, &pic);

		if (!res)
		{
			bool usable = pic.p.w == CPU1_FRAME_W && pic.p.h == CPU1_FRAME_H &&
						  pic.p.bpc == 8 && pic.p.layout == DAV1D_PIXEL_LAYOUT_I420;
			if (usable)
				_convert(&pic, _slot(cpu1.head));
			dav1d_picture_unref(&pic);
			if (!usable)
				break;

			_dsb();
			cpu1.head++;
			starved = 0;
		}
		else if (res != DAV1D_ERR(EAGAIN) || ++starved > 64)
			break;
	}

	if (cpu1.quit)
		return;

	cpu1.failed = 1;
	if (data.sz)
		dav1d_data_unref(&data);
	dav1d_close(&ctx);
}

void __attribute__((noreturn)) secondary_main(u32 core)
{
	cpu1.alive[core - 1] = 1;
	_dsb();
	_sev();

	if (core == 1)
	{
		_pool_reset();
		_decode();
		cpu1.workers_exit = 1;
		_dsb();
		_sev();
	}
	else
		_worker(&cpu1.worker[core - 2]);

	_core_stop();
}

static const pmc_power_rail_t core_rails[CORES] = { POWER_RAIL_CE1, POWER_RAIL_CE2, POWER_RAIL_CE3 };

static void _power_down()
{
	for (u32 i = 0; i < CORES; i++)
	{
		if (cpu1.alive[i] && !cpu1.stopped[i])
			continue;

		CLOCK(CLK_RST_CONTROLLER_RST_CPUG_CMPLX_SET) = RESET_BITS(i + 1);
		pmc_domain_pwrgate_set(core_rails[i], DISABLE);
	}
	cpu1_powered = false;
}

static bool _all(volatile u32 *flags)
{
	for (u32 i = 0; i < CORES; i++)
		if (!flags[i])
			return false;
	return true;
}

bool cpu1_decoder_start(const u8 *ivf, u32 size)
{
	cpu1_decoder_stop();

	memset(&cpu1, 0, sizeof(cpu1));
	cpu1.ivf = ivf;
	cpu1.size = size;

	u32 ttbr;
	__asm__ volatile("mrc p15, 0, %0, c2, c0, 0" : "=r"(ttbr));
	cpu1_ttbr0 = (ttbr & ~0x7Fu) | 0x4A;
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 1" :: "r"(&cpu1_ttbr0) : "memory"); // Clean to DRAM.
	_dsb();

	EXCP_VEC(EVP_CPU_RESET_VECTOR) = (u32)_start;
	cpu1_powered = true;
	for (u32 i = 0; i < CORES; i++)
	{
		CLOCK(CLK_RST_CONTROLLER_RST_CPUG_CMPLX_SET) = RESET_BITS(i + 1);
		if (pmc_domain_pwrgate_set(core_rails[i], ENABLE))
		{
			_power_down();
			return false;
		}
		usleep(10);
		CLOCK(CLK_RST_CONTROLLER_RST_CPUG_CMPLX_CLR) = RESET_BITS(i + 1);
	}

	u32 deadline = get_tmr_ms() + 100;
	while (!_all(cpu1.alive))
	{
		if ((s32)(deadline - get_tmr_ms()) <= 0)
		{
			cpu1_decoder_stop();
			return false;
		}
	}

	return true;
}

void cpu1_decoder_stop()
{
	if (!cpu1_powered)
		return;

	cpu1.quit = 1;
	_dsb();
	_sev();

	u32 deadline = get_tmr_ms() + 500;
	while (!_all(cpu1.stopped) && (s32)(deadline - get_tmr_ms()) > 0)
		_sev();

	usleep(2000);
	_power_down();
}

u32 cpu1_decoder_frames()
{
	u32 head = cpu1.head;
	_dmb();
	return head;
}

bool cpu1_decoder_failed()
{
	return cpu1.failed;
}

const u8 *cpu1_decoder_frame(u32 seq)
{
	return _slot(seq);
}

void cpu1_decoder_release(u32 seq)
{
	_dmb();
	cpu1.tail = seq;
	_dsb();
	_sev();
}
