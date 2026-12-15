/*
 *
 * Copyright (c) 2026 Souldbminer
 * Copyright (c) 2025 averne <averne381@gmail.com>.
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
#include <stdint.h>
#include <string.h>

#include <display/nvdec.h>
#include <libs/fatfs/ff.h>
#include <soc/t210.h>
#include <soc/timer.h>
#include <storage/sd.h>

#undef true
#undef false
#include <stdbool.h>
#include <envideo/envideo.h>

#include "envideo_bm.h"
#include "video_mem.h"

#define NVDEC_EXECUTE            0x300
#define  EXECUTE_AWAKEN          (1u << 8)
#define NVDEC_SET_STATUS_OFFSET  0x424

#define CMDBUF_METHODS 192
#define FW_MAX         0x40000

void cpu0_dcache_clean(u32 start, u32 len);
void bpmp_mmu_maintenance(u32 op, bool force);

// On CPU0 this cleans and invalidates the whole data cache.
static void _flush(void) { bpmp_mmu_maintenance(0, false); }

struct EnvideoDevice  { int unused; };
struct EnvideoChannel { EnvideoEngine engine; };

struct EnvideoMap
{
	uint8_t *mem;
	size_t size;
	int owned;
};

struct EnvideoCmdbuf
{
	EnvideoEngine engine;
	uint32_t count;
	struct { uint32_t method, value; } cmds[CMDBUF_METHODS];
};

static uint8_t _fw[FW_MAX] __attribute__((aligned(256)));
static uint32_t _fw_size;

int envideo_bm_boot(void)
{
	static int res = -1;

	if (res >= 0)
		return res;

	int mounted = sd_get_card_mounted();
	if (sd_mount())
		return -1;

	FIL fp;
	UINT done = 0;
	uint32_t size = 0;
	if (f_open(&fp, "bootloader/sys/nvdec.bin", FA_READ) == FR_OK)
	{
		uint32_t length = f_size(&fp);
		if (length <= FW_MAX && f_read(&fp, _fw, length, &done) == FR_OK && done == length)
			size = length;
		f_close(&fp);
	}

	if (!mounted)
		sd_unmount();

	if (!size)
		return -1;

	_fw_size = size;
	res = nvdec_init(_fw, size);
	return res;
}

int envideo_device_create(EnvideoDevice **device)
{
	static EnvideoDevice dev;

	if (envideo_bm_boot())
		return ENVIDEO_RC_SYSTEM(ENODEV);

	*device = &dev;
	return 0;
}

int envideo_device_destroy(EnvideoDevice *device) { return 0; }

EnvideoDeviceInfo envideo_device_get_info(EnvideoDevice *device)
{
	EnvideoDeviceInfo info = { .tegra_layout = true };
	return info;
}

int envideo_fence_wait(EnvideoDevice *device, EnvideoFence fence, uint64_t timeout_us) { return 0; }

int envideo_fence_poll(EnvideoDevice *device, EnvideoFence fence, bool *is_done)
{
	*is_done = true;
	return 0;
}

int envideo_map_create(EnvideoDevice *device, EnvideoMap **map, size_t size, size_t align, EnvideoMapFlags flags)
{
	EnvideoMap *m = nyxff_calloc(1, sizeof(*m));
	if (!m)
		return ENVIDEO_RC_SYSTEM(ENOMEM);

	if (align < ENVIDEO_MAP_ALIGN)
		align = ENVIDEO_MAP_ALIGN;
	m->mem = nyxff_memalign(align, size);
	if (!m->mem)
	{
		nyxff_free(m);
		return ENVIDEO_RC_SYSTEM(ENOMEM);
	}
	memset(m->mem, 0, size);
	m->size  = size;
	m->owned = 1;

	*map = m;
	return 0;
}

int envideo_map_from_va(EnvideoDevice *device, EnvideoMap **map, void *mem, size_t size, size_t align, EnvideoMapFlags flags)
{
	EnvideoMap *m = nyxff_calloc(1, sizeof(*m));
	if (!m)
		return ENVIDEO_RC_SYSTEM(ENOMEM);

	m->mem  = mem;
	m->size = size;

	*map = m;
	return 0;
}

int envideo_map_destroy(EnvideoMap *map)
{
	if (!map)
		return 0;

	if (map->owned)
		nyxff_free(map->mem);
	nyxff_free(map);
	return 0;
}

int envideo_map_realloc(EnvideoMap *map, size_t size, size_t align)
{
	if (align < ENVIDEO_MAP_ALIGN)
		align = ENVIDEO_MAP_ALIGN;

	uint8_t *mem = nyxff_memalign(align, size);
	if (!mem)
		return ENVIDEO_RC_SYSTEM(ENOMEM);

	memset(mem, 0, size);
	memcpy(mem, map->mem, size < map->size ? size : map->size);
	nyxff_free(map->mem);
	map->mem  = mem;
	map->size = size;
	return 0;
}

int envideo_map_pin(EnvideoMap *map, EnvideoChannel *channel) { return 0; }

int envideo_map_cache_op(EnvideoMap *map, size_t offset, size_t len, EnvideoCacheFlags flags)
{
	_flush();
	return 0;
}

size_t   envideo_map_get_size(EnvideoMap *map)     { return map->size; }
void    *envideo_map_get_cpu_addr(EnvideoMap *map) { return map->mem; }
uint64_t envideo_map_get_gpu_addr(EnvideoMap *map) { return (uintptr_t)map->mem; }

int envideo_channel_create(EnvideoDevice *device, EnvideoChannel **channel, EnvideoEngine engine)
{
	// The NVJPG engine isn't booted.
	if (engine != EnvideoEngine_Nvdec && engine != EnvideoEngine_Copy)
		return ENVIDEO_RC_SYSTEM(ENOSYS);

	EnvideoChannel *c = nyxff_calloc(1, sizeof(*c));
	if (!c)
		return ENVIDEO_RC_SYSTEM(ENOMEM);
	c->engine = engine;

	*channel = c;
	return 0;
}

int envideo_channel_destroy(EnvideoChannel *channel)
{
	nyxff_free(channel);
	return 0;
}

void gfx_printf(const char *fmt, ...);

static int _report_lines;

static void _report(const char *what, uint32_t arg, const volatile uint32_t *status, uint32_t jobs)
{
	if (_report_lines >= 4)
		return;
	_report_lines++;

	gfx_printf("nvdec: %s %x, job %d, idle %x cpuctl %x, MC %x %x %x\n", what, arg, jobs, nvdec_idlestate(),
		nvdec_cpuctl(), MC(0x0), MC(0x8), MC(0xC));
	if (status)
		gfx_printf("  status: %d MBs ok, %d bad, %d cycles, error %x\n", status[0], status[1], status[2], status[3]);
}

static int _run(const EnvideoCmdbuf *cmdbuf, volatile uint32_t **status)
{
	volatile uint32_t *s = NULL;

	for (uint32_t i = 0; i < cmdbuf->count; i++)
	{
		uint32_t method = cmdbuf->cmds[i].method;
		uint32_t value  = cmdbuf->cmds[i].value;

		if (method == NVDEC_SET_STATUS_OFFSET)
			s = (volatile uint32_t *)((uintptr_t)value << 8);

		if (method == NVDEC_EXECUTE)
		{
			if (!s)
				return ENVIDEO_RC_SYSTEM(EINVAL);
			s[2] = 0xFFFFFFFF; // The cycle count.
			_flush();

			// Nothing acknowledges the interrupt it would ask for.
			value &= ~EXECUTE_AWAKEN;
		}

		nvdec_method(method, value);
		usleep(10);
	}

	if (!(*status = s))
		return 0;

	uint32_t start = get_tmr_us();
	do {
		if (get_tmr_us() - start > 500000)
			return ENVIDEO_RC_ENGINE(ETIMEDOUT);
		usleep(20);
		_flush();
	} while (s[2] == 0xFFFFFFFF);

	return 0;
}

int envideo_channel_submit(EnvideoChannel *channel, EnvideoCmdbuf *cmdbuf, EnvideoFence *fence)
{
	static EnvideoFence last;
	static uint32_t jobs;

	if (channel->engine == EnvideoEngine_Nvdec)
	{
		volatile uint32_t *status = NULL;

		jobs++;
		int err = _run(cmdbuf, &status);
		if (err)
		{
			// Frames and references are in DRAM, so a restarted engine can go on.
			_report("no status, restarting, methods", cmdbuf->count, status, jobs);
			if (!nvdec_init(_fw, _fw_size))
				err = _run(cmdbuf, &status);
			if (err)
			{
				_report("still no status, methods", cmdbuf->count, status, jobs);
				return err;
			}
		}

		// FFmpeg only looks at this when the next frame starts.
		if (status && (status[1] || status[3]))
			_report("decode errors, methods", cmdbuf->count, status, jobs);
	}

	*fence = ++last;
	return 0;
}

int envideo_cmdbuf_create(EnvideoChannel *channel, EnvideoCmdbuf **cmdbuf)
{
	EnvideoCmdbuf *c = nyxff_calloc(1, sizeof(*c));
	if (!c)
		return ENVIDEO_RC_SYSTEM(ENOMEM);

	*cmdbuf = c;
	return 0;
}

int envideo_cmdbuf_destroy(EnvideoCmdbuf *cmdbuf)
{
	nyxff_free(cmdbuf);
	return 0;
}

int envideo_cmdbuf_add_memory(EnvideoCmdbuf *cmdbuf, const EnvideoMap *map, uint32_t offset, uint32_t size) { return 0; }
int envideo_cmdbuf_clear(EnvideoCmdbuf *cmdbuf) { cmdbuf->count = 0; return 0; }
int envideo_cmdbuf_begin(EnvideoCmdbuf *cmdbuf, EnvideoEngine engine) { cmdbuf->engine = engine; return 0; }
int envideo_cmdbuf_end(EnvideoCmdbuf *cmdbuf) { return 0; }
int envideo_cmdbuf_wait_fence(EnvideoCmdbuf *cmdbuf, EnvideoFence fence) { return 0; }

int envideo_cmdbuf_push_value(EnvideoCmdbuf *cmdbuf, uint32_t offset, uint32_t value)
{
	if (cmdbuf->count >= CMDBUF_METHODS)
		return ENVIDEO_RC_SYSTEM(ENOMEM);

	cmdbuf->cmds[cmdbuf->count].method = offset;
	cmdbuf->cmds[cmdbuf->count].value  = value;
	cmdbuf->count++;
	return 0;
}

int envideo_cmdbuf_push_reloc(EnvideoCmdbuf *cmdbuf, uint32_t offset, const EnvideoMap *target,
	uint32_t target_offset, EnvideoRelocType reloc_type, int shift)
{
	return envideo_cmdbuf_push_value(cmdbuf, offset, ((uintptr_t)target->mem + target_offset) >> shift);
}

int envideo_dfs_initialize(EnvideoChannel *channel, float framerate) { return 0; }
int envideo_dfs_finalize(EnvideoChannel *channel) { return 0; }
int envideo_dfs_update(EnvideoChannel *channel, int len, int cycles) { return 0; }
int envideo_dfs_commit(EnvideoChannel *channel) { return 0; }

// Offset of byte x, y. A GOB is 64 bytes by 8 rows, a block is gobs of them high.
static uint32_t _tiled_offset(uint32_t x, uint32_t y, uint32_t stride, uint32_t gobs)
{
	uint32_t block = (y / (8 * gobs)) * (stride / 64) + x / 64;
	uint32_t gob = (y / 8) % gobs;
	uint32_t in = (x & 0xF) | ((y & 1) << 4) | ((x & 0x10) << 1) | ((y & 6) << 5) | ((x & 0x20) << 3);

	return (block * gobs + gob) * 512 + in;
}

// Done on the CPU, straight away. Only to and from linear memory.
int envideo_surface_transfer(EnvideoCmdbuf *cmdbuf, EnvideoSurfaceInfo *src, EnvideoSurfaceInfo *dst)
{
	if (dst->tiled)
		return ENVIDEO_RC_SYSTEM(ENOSYS);

	const uint8_t *in = src->map->mem + src->map_offset;
	uint8_t *out = dst->map->mem + dst->map_offset;
	uint32_t width  = src->width < dst->width ? src->width : dst->width;
	uint32_t height = src->height < dst->height ? src->height : dst->height;

	_flush();
	for (uint32_t y = 0; y < height; y++)
	{
		if (!src->tiled)
		{
			memcpy(out + y * dst->stride, in + y * src->stride, width);
			continue;
		}

		for (uint32_t x = 0; x < width; x += 16)
			memcpy(out + y * dst->stride + x, in + _tiled_offset(x, y, src->stride, src->gob_height),
				width - x < 16 ? width - x : 16);
	}
	_flush();

	return 0;
}

int envideo_get_decode_constraints(EnvideoDevice *device, EnvideoDecodeConstraints *c)
{
	uint32_t min = 0x30, min_h = 0x10, max = 0x1000, mbs = 0x10000;
	int depth = 8;

	c->supported = false;

	switch (c->codec)
	{
	case EnvideoCodec_Mpeg1:
	case EnvideoCodec_Mpeg2:
		max = 0xFF0; mbs = 0xFF00;
		break;
	case EnvideoCodec_Mpeg4:
	case EnvideoCodec_Vc1:
		max = 0x7F0; mbs = 0x2000;
		break;
	case EnvideoCodec_H264:
	case EnvideoCodec_Vp8:
		break;
	case EnvideoCodec_H265:
		min = min_h = 0x90; depth = 10;
		break;
	case EnvideoCodec_Vp9:
		min = min_h = 0x80; mbs = 0x9000;
		break;
	default:
		return 0;
	}

	if (c->depth > depth || c->subsample != EnvideoSubsampling_420)
		return 0;

	c->supported  = true;
	c->min_width  = min;
	c->min_height = min_h;
	c->max_width  = max;
	c->max_height = max;
	c->max_mbs    = mbs;
	return 0;
}
