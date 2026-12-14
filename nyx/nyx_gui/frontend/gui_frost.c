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

#pragma GCC optimize("O3")

#include <string.h>
#include <arm_neon.h>

#include <bdk.h>
#include <libs/lvgl/lvgl.h>
#include <libs/lvgl/lv_core/lv_vdb.h>

#include "gui_frost.h"

/*
 * The blur works on a copy of the picture shrunk by FS_SCALE. Pixels are
 * 32 bits and every operation treats them as four independent bytes, so the
 * alpha of the popup copies is blurred with the colors. Blurring is a 1-2-1
 * filter, horizontal then vertical. Growing it back to full size is a bilinear
 * filter whose weights repeat every FS_SCALE pixels.
 */
#define FS_SCALE 2
#define FS_W     (1280 / FS_SCALE)
#define FS_H     (720 / FS_SCALE)
#define FS_PAD   8

// Wallpaper blur. The images are too big for the 8 MiB of the CPU0 image, so
// they come from the heap.
static u32 *fs_blur;
static u32 *fs_tmp;
static bool fs_valid;

// Several popups can be open at once, each keeps a blur of what is under it.
#define CT_SLOTS 3

typedef struct
{
	u32 px[FS_W * FS_H + FS_PAD]; // Premultiplied color, alpha in the top byte.
	lv_area_t key;                // The popup's coordinates.
	lv_area_t area;               // The part of it on screen.
	u32 w, h;
	bool valid;
} ct_slot_t;

static ct_slot_t *ct;
static u32 ct_next;

// Scratch rows.
static u32 sp_w[FS_W + FS_PAD];
static u32 sp_c[FS_W + FS_PAD];
static u32 up_w[FS_W * FS_SCALE + 2 * FS_SCALE + FS_PAD];
static u32 up_c[FS_W * FS_SCALE + 2 * FS_SCALE + FS_PAD];
static u32 line[FS_W + 8 * FS_PAD];

static u32 fs_strength;

// See the backdrop below.
static bool fs_backdrop;
static u32 fs_bd_frame;
static u32 fs_bd_addr, fs_bd_w, fs_bd_h;
static u32 fs_last;

// VIC blur state: 0 not tried yet, 1 works, -1 failed.
static s32 fs_vic;

// Two tables, one with a gain just below 1 and one just above.
#define FS_TABLE_LO VIC_FILTER_ADDR
#define FS_TABLE_HI (VIC_FILTER_ADDR + 0x4000)

// The sum of the ten taps that VIC treats as 1.0.
static u32 fs_unity;

static u32 _isqrt(u32 v)
{
	u32 r = 0;
	while ((r + 1) * (r + 1) <= v)
		r++;

	return r;
}

static u32 _passes(void)
{
	return 1 + (MAX(fs_strength, 1) - 1) * 3;
}

static inline uint8x8_t _14641_half(uint8x8_t a, uint8x8_t b, uint8x8_t c, uint8x8_t d, uint8x8_t e)
{
	uint16x8_t s = vaddl_u8(a, e);
	s = vmlaq_n_u16(s, vaddl_u8(b, d), 4);
	s = vmlal_u8(s, c, vdup_n_u8(6));

	return vrshrn_n_u16(s, 4);
}

// (a + 4b + 6c + 4d + e) / 16, the same as two 1-2-1 passes in one.
static inline uint8x16_t _14641(uint8x16_t a, uint8x16_t b, uint8x16_t c, uint8x16_t d, uint8x16_t e)
{
	return vcombine_u8(
		_14641_half(vget_low_u8(a), vget_low_u8(b), vget_low_u8(c), vget_low_u8(d), vget_low_u8(e)),
		_14641_half(vget_high_u8(a), vget_high_u8(b), vget_high_u8(c), vget_high_u8(d), vget_high_u8(e)));
}

// One five tap pass with its taps 'd' pixels apart, horizontal then vertical.
// Vectors may run past a row; the next row overwrites that and the buffers
// are padded at the end.
static void _pass(u32 *a, u32 *b, u32 w, u32 h, u32 d)
{
	u32 bytes = w * 4, pad = 2 * d, step = 4 * d;

	for (u32 j = 0; j < h; j++)
	{
		// Padding on each side, copies of the edge.
		u32 *row = a + j * w;
		for (u32 k = 0; k < pad; k++)
			line[k] = row[0];
		memcpy(line + pad, row, bytes);
		for (u32 k = w + pad; k < w + 2 * pad + 4; k++)
			line[k] = row[w - 1];

		const u8 *l = (const u8 *)line;
		u8 *out = (u8 *)(b + j * w);
		for (u32 i = 0; i < bytes; i += 16)
			vst1q_u8(out + i, _14641(vld1q_u8(l + i), vld1q_u8(l + i + step), vld1q_u8(l + i + 2 * step),
				vld1q_u8(l + i + 3 * step), vld1q_u8(l + i + 4 * step)));
	}

	for (s32 j = 0; j < (s32)h; j++)
	{
		s32 last = h - 1, far = 2 * d;
		const u8 *p2 = (const u8 *)(b + MAX(j - far, 0) * w);
		const u8 *p1 = (const u8 *)(b + MAX(j - (s32)d, 0) * w);
		const u8 *c  = (const u8 *)(b + j * w);
		const u8 *n1 = (const u8 *)(b + MIN(j + (s32)d, last) * w);
		const u8 *n2 = (const u8 *)(b + MIN(j + far, last) * w);
		u8 *out = (u8 *)(a + j * w);

		for (u32 i = 0; i < bytes; i += 16)
			vst1q_u8(out + i, _14641(vld1q_u8(p2 + i), vld1q_u8(p1 + i), vld1q_u8(c + i),
				vld1q_u8(n1 + i), vld1q_u8(n2 + i)));
	}
}

// Blurs the w x h image 'a' in place, 'b' is scratch.
static void _blur(u32 *a, u32 *b, u32 w, u32 h)
{
	// A pass with spacing d spreads by d * d, and they add up. Growing the
	// spacing reaches a wide blur in a handful of passes.
	u32 left = 2 * _passes();

	for (u32 d = 1; d * d <= left; d++)
	{
		_pass(a, b, w, h, d);
		left -= d * d;
	}

	while (left)
	{
		u32 d = _isqrt(left);
		_pass(a, b, w, h, d);
		left -= d * d;
	}
}

// Small pixels lo..hi of row 'a' blended toward row 'b' by wy / 256 (a
// multiple of 2), stored one place to the right in 'sp' with edge copies.
static void _prep(u32 *sp, const u32 *a, const u32 *b, u32 wy, u32 n, s32 lo, s32 hi)
{
	if (lo < 0)
		lo = 0;
	if (hi > (s32)n - 1)
		hi = n - 1;

	u32 from = lo * 4, to = (hi + 1) * 4;

	if (!wy)
		memcpy(sp + 1 + lo, a + lo, to - from);
	else
	{
		s16 k = wy >> 1;
		for (u32 i = from; i < to; i += 8)
		{
			uint8x8_t va = vld1_u8((const u8 *)a + i);
			uint8x8_t vb = vld1_u8((const u8 *)b + i);
			int16x8_t d = vreinterpretq_s16_u16(vsubl_u8(vb, va));
			d = vshrq_n_s16(vmulq_n_s16(d, k), 7);
			int16x8_t s = vaddq_s16(vreinterpretq_s16_u16(vmovl_u8(va)), d);
			vst1_u8((u8 *)(sp + 1) + i, vqmovun_s16(s));
		}
	}

	if (!lo)
		sp[0] = sp[1];
	if (hi == (s32)n - 1)
		sp[n + 1] = sp[n + 2] = sp[n];
}

// Grows 'groups' groups of eight pixels, the first starting at 2 * m0 + 1: a
// small pixel, then its average with the next one, and so on.
static void _up(u32 *dst, const u32 *sp, s32 m0, u32 groups)
{
	const u32 *src = sp + m0 + 1;
	u8 *out = (u8 *)dst;

	for (u32 g = 0; g < groups; g++, src += 4, out += 32)
	{
		uint8x16_t a = vld1q_u8((const u8 *)src);
		uint8x16_t half = vrhaddq_u8(a, vld1q_u8((const u8 *)(src + 1)));
		uint32x4x2_t z = vzipq_u32(vreinterpretq_u32_u8(a), vreinterpretq_u32_u8(half));
		vst1q_u8(out, vreinterpretq_u8_u32(z.val[0]));
		vst1q_u8(out + 16, vreinterpretq_u8_u32(z.val[1]));
	}
}

static inline void _axis(s32 pos, u32 max, u32 *i0, u32 *i1, u32 *w)
{
	// Small pixel centers are at FS_SCALE * i + FS_SCALE / 2.
	s32 f = pos * (256 / FS_SCALE) - 128;
	u32 a = 0, wt = 0;
	if (f > 0)
	{
		a = f >> 8;
		wt = f & 255;
	}
	u32 b = a + 1;
	if (b >= max)
		b = a = max - 1;
	*i0 = a;
	*i1 = b;
	*w = wt;
}

static bool _clip(const lv_area_t *coords, const lv_area_t *mask, lv_area_t *area, lv_vdb_t **vdb)
{
	lv_area_t clip;

	*vdb = lv_vdb_get();
	if (!*vdb)
		return false;

	return lv_area_intersect(&clip, coords, mask) && lv_area_intersect(area, &clip, &(*vdb)->area);
}

static inline void _span(const lv_area_t *coords, uint16_t radius, lv_coord_t y, const lv_area_t *area,
	lv_coord_t *xs, lv_coord_t *xe)
{
	lv_coord_t inset = 0;

	if (radius)
	{
		lv_coord_t d = MIN(y - coords->y1, coords->y2 - y);
		if (d < radius)
		{
			lv_coord_t r = radius;
			inset = r - (lv_coord_t)_isqrt(r * r - (r - d) * (r - d));
		}
	}

	*xs = MAX(area->x1, coords->x1 + inset);
	*xe = MIN(area->x2, coords->x2 - inset);
}

// Group range covering the pixels xs..xe, with x counted from the image origin.
static inline void _groups(s32 xs, s32 xe, s32 *m0, u32 *groups, s32 *skip)
{
	*m0 = (xs - 1) >> 1;
	*groups = ((xe - (2 * *m0 + 1)) >> 3) + 1;
	*skip = xs - (2 * *m0 + 1);
}

static void _store(lv_color_t *dst, const u32 *src, u32 count)
{
	uint32x4_t alpha = vdupq_n_u32(0xFF000000);
	u32 i = 0;

	for (; i + 4 <= count; i += 4)
		vst1q_u8((u8 *)(dst + i), vreinterpretq_u8_u32(vorrq_u32(vreinterpretq_u32_u8(vld1q_u8((const u8 *)(src + i))), alpha)));
	for (; i < count; i++)
		dst[i].full = src[i] | 0xFF000000;
}

static bool _see_through(void);

// Premultiplied to straight alpha, for pixels that VIC blends.
static void _store_straight(lv_color_t *dst, const u32 *src, u32 count)
{
	static u32 recip[256];
	if (!recip[255])
		for (u32 a = 1; a < 256; a++)
			recip[a] = (255 << 16) / a;

	for (u32 i = 0; i < count; i++)
	{
		u32 c = src[i], a = c >> 24, k = recip[a];
		u32 r = MIN((((c >> 16) & 0xFF) * k) >> 16, 255);
		u32 g = MIN((((c >> 8) & 0xFF) * k) >> 16, 255);
		u32 b = MIN(((c & 0xFF) * k) >> 16, 255);

		dst[i].full = (a << 24) | (r << 16) | (g << 8) | b;
	}
}

// Takes a blurred copy of what is already drawn in 'coords'.
static bool _content_capture(const lv_area_t *coords, lv_vdb_t *vdb, ct_slot_t *slot)
{
	lv_area_t a = *coords;

	if (a.x1 < 0) a.x1 = 0;
	if (a.y1 < 0) a.y1 = 0;
	if (a.x2 > 1279) a.x2 = 1279;
	if (a.y2 > 719) a.y2 = 719;

	// The whole popup must be inside the buffer being drawn.
	if (a.x1 < vdb->area.x1 || a.x2 > vdb->area.x2 || a.y1 < vdb->area.y1 || a.y2 > vdb->area.y2)
		return false;

	s32 w = a.x2 - a.x1 + 1, h = a.y2 - a.y1 + 1;
	s32 sw = (w + FS_SCALE - 1) / FS_SCALE, sh = (h + FS_SCALE - 1) / FS_SCALE;
	lv_coord_t vw = lv_area_get_width(&vdb->area);

	static const u8 pick[8] = { 3, 3, 3, 3, 7, 7, 7, 7 };
	static const u8 amask[16] = { 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF };
	uint8x8_t idx = vld1_u8(pick);
	uint8x16_t am = vld1q_u8(amask);

	for (s32 j = 0; j < sh; j++)
	{
		s32 y0 = MIN(j * 2, h - 1);
		s32 y1 = MIN(j * 2 + 1, h - 1);
		const u32 *r0 = (const u32 *)vdb->buf + (a.y1 + y0 - vdb->area.y1) * vw + (a.x1 - vdb->area.x1);
		const u32 *r1 = (const u32 *)vdb->buf + (a.y1 + y1 - vdb->area.y1) * vw + (a.x1 - vdb->area.x1);
		u32 *out = slot->px + j * sw;
		s32 i = 0;

		// Four blocks at a time while all eight pixels are inside the popup.
		for (; i * 2 + 8 <= w; i += 4)
		{
			uint32x4x2_t p = vld2q_u32((const uint32_t *)(r0 + i * 2));
			uint32x4x2_t q = vld2q_u32((const uint32_t *)(r1 + i * 2));
			uint8x16_t v[4] = {
				vreinterpretq_u8_u32(p.val[0]), vreinterpretq_u8_u32(p.val[1]),
				vreinterpretq_u8_u32(q.val[0]), vreinterpretq_u8_u32(q.val[1])
			};

			// Premultiply: c * (a + 1) / 256, the alpha byte keeps its own value.
			for (u32 k = 0; k < 4; k++)
			{
				uint8x8_t l = vget_low_u8(v[k]), hgh = vget_high_u8(v[k]);
				uint8x8_t al = vtbl1_u8(l, idx), ah = vtbl1_u8(hgh, idx);
				uint8x8_t pl = vshrn_n_u16(vaddw_u8(vmull_u8(l, al), l), 8);
				uint8x8_t ph = vshrn_n_u16(vaddw_u8(vmull_u8(hgh, ah), hgh), 8);
				v[k] = vbslq_u8(am, v[k], vcombine_u8(pl, ph));
			}

			uint8x16_t avg = vhaddq_u8(vrhaddq_u8(v[0], v[1]), vrhaddq_u8(v[2], v[3]));
			vst1q_u8((u8 *)(out + i), avg);
		}

		// The rest, clamped to the popup's edge.
		for (; i < sw; i++)
		{
			u32 rb = 0, g = 0, al = 0;
			for (u32 s = 0; s < 4; s++)
			{
				s32 x = MIN(i * 2 + (s & 1), w - 1);
				u32 px = (s >> 1) ? r1[x] : r0[x];
				u32 alpha = px >> 24;
				u32 f = alpha + 1;
				rb += (((px & 0x00FF00FF) * f) >> 8) & 0x00FF00FF;
				g  += (((px & 0x0000FF00) * f) >> 8) & 0x0000FF00;
				al += alpha;
			}
			out[i] = ((rb >> 2) & 0x00FF00FF) | ((g >> 2) & 0x0000FF00) | ((al >> 2) << 24);
		}
	}

	_blur(slot->px, fs_tmp, sw, sh);

	slot->key = *coords;
	slot->area = a;
	slot->w = sw;
	slot->h = sh;
	slot->valid = true;

	return true;
}

static bool _see_through(void)
{
	return fs_backdrop && gui_wallpaper_frame();
}

static void _fill_wallpaper(const lv_area_t *coords, const lv_area_t *mask, uint16_t radius)
{
	lv_area_t area;
	lv_vdb_t *vdb;
	bool hole = _see_through();

	if ((!fs_valid && !hole) || !_clip(coords, mask, &area, &vdb))
		return;

	lv_coord_t vw = lv_area_get_width(&vdb->area);

	for (lv_coord_t y = area.y1; y <= area.y2; y++)
	{
		lv_coord_t xs, xe;
		_span(coords, radius, y, &area, &xs, &xe);
		if (xe < xs)
			continue;

		// VIC shows the blur there.
		if (hole)
		{
			memset(vdb->buf + (u32)(y - vdb->area.y1) * vw + (xs - vdb->area.x1), 0, (xe - xs + 1) * sizeof(lv_color_t));
			continue;
		}

		s32 m0, skip;
		u32 groups;
		_groups(xs, xe, &m0, &groups, &skip);

		u32 v0, v1, wy;
		_axis(y, FS_H, &v0, &v1, &wy);
		_prep(sp_w, fs_blur + v0 * FS_W, fs_blur + v1 * FS_W, wy, FS_W, m0, m0 + 4 * groups);
		_up(up_w, sp_w, m0, groups);

		_store(vdb->buf + (u32)(y - vdb->area.y1) * vw + (xs - vdb->area.x1), up_w + skip, xe - xs + 1);
	}
}

// Blurred content under the popup, over the live blurred wallpaper where it is see-through.
static void _fill_content(const lv_area_t *coords, const lv_area_t *mask, uint16_t radius)
{
	lv_area_t area;
	lv_vdb_t *vdb;

	if (!_clip(coords, mask, &area, &vdb))
		return;

	// A redraw of the whole popup takes a new copy. Partial ones reuse it.
	ct_slot_t *slot = NULL;
	for (u32 i = 0; i < CT_SLOTS; i++)
		if (ct[i].valid && !memcmp(&ct[i].key, coords, sizeof(lv_area_t)))
			slot = &ct[i];

	if (!_content_capture(coords, vdb, slot ? slot : &ct[ct_next]))
	{
		if (!slot)
		{
			_fill_wallpaper(coords, mask, radius);
			return;
		}
	}
	else if (!slot)
	{
		slot = &ct[ct_next];
		ct_next = (ct_next + 1) % CT_SLOTS;
	}

	lv_coord_t vw = lv_area_get_width(&vdb->area);
	u32 sw = slot->w, sh = slot->h;

	for (lv_coord_t y = area.y1; y <= area.y2; y++)
	{
		lv_coord_t xs, xe;
		_span(coords, radius, y, &area, &xs, &xe);
		if (xe < xs)
			continue;

		s32 mc, skip_c;
		u32 groups_c;
		_groups(xs - slot->area.x1, xe - slot->area.x1, &mc, &groups_c, &skip_c);

		u32 c0, c1, cy;
		_axis(y - slot->area.y1, sh, &c0, &c1, &cy);
		_prep(sp_c, slot->px + c0 * sw, slot->px + c1 * sw, cy, sw, mc, mc + 4 * groups_c);
		_up(up_c, sp_c, mc, groups_c);

		u32 count = xe - xs + 1;
		lv_color_t *dst = vdb->buf + (u32)(y - vdb->area.y1) * vw + (xs - vdb->area.x1);

		if (_see_through())
		{
			_store_straight(dst, up_c + skip_c, count);
			continue;
		}

		if (!fs_valid)
		{
			_store(dst, up_c + skip_c, count);
			continue;
		}

		s32 mw, skip_w;
		u32 groups_w;
		_groups(xs, xe, &mw, &groups_w, &skip_w);

		u32 v0, v1, wy;
		_axis(y, FS_H, &v0, &v1, &wy);
		_prep(sp_w, fs_blur + v0 * FS_W, fs_blur + v1 * FS_W, wy, FS_W, mw, mw + 4 * groups_w);
		_up(up_w, sp_w, mw, groups_w);

		// Popup color plus wallpaper through the part that is see-through.
		static const u8 pick[8] = { 3, 3, 3, 3, 7, 7, 7, 7 };
		uint8x8_t idx = vld1_u8(pick);
		uint8x8_t full = vdup_n_u8(255);
		uint32x4_t alpha = vdupq_n_u32(0xFF000000);
		const u32 *pc = up_c + skip_c, *pw = up_w + skip_w;
		u32 i = 0;

		for (; i + 4 <= count; i += 4)
		{
			uint8x16_t c = vld1q_u8((const u8 *)(pc + i));
			uint8x16_t w = vld1q_u8((const u8 *)(pw + i));
			uint8x8_t inv_lo = vsub_u8(full, vtbl1_u8(vget_low_u8(c), idx));
			uint8x8_t inv_hi = vsub_u8(full, vtbl1_u8(vget_high_u8(c), idx));
			uint8x8_t lo = vqadd_u8(vget_low_u8(c), vrshrn_n_u16(vmull_u8(vget_low_u8(w), inv_lo), 8));
			uint8x8_t hi = vqadd_u8(vget_high_u8(c), vrshrn_n_u16(vmull_u8(vget_high_u8(w), inv_hi), 8));
			vst1q_u8((u8 *)(dst + i), vreinterpretq_u8_u32(vorrq_u32(vreinterpretq_u32_u8(vcombine_u8(lo, hi)), alpha)));
		}
		for (; i < count; i++)
		{
			u32 c = pc[i], w = pw[i];
			u32 inv = 255 - (c >> 24);
			u32 rb = (c & 0x00FF00FF) + ((((w & 0x00FF00FF) * inv + 0x00800080) >> 8) & 0x00FF00FF);
			u32 g  = (c & 0x0000FF00) + ((((w & 0x0000FF00) * inv + 0x00008000) >> 8) & 0x0000FF00);
			dst[i].full = 0xFF000000 | (rb & 0x00FF00FF) | (g & 0x0000FF00);
		}
	}
}

static void _fill(const lv_area_t *coords, const lv_area_t *mask, uint16_t radius, uint8_t mode)
{
	if (mode == 2)
		_fill_content(coords, mask, radius);
	else
		_fill_wallpaper(coords, mask, radius);
}

#define FS_REFRESH_MS 1

static lv_task_t *fs_task;

static void _tick(void *unused);

void gui_frost_set_strength(u32 strength)
{
	fs_strength = MIN(strength, 10);
	fs_last = 0;
	fs_bd_frame = 0;
	if (fs_strength && !fs_blur)
	{
		fs_blur = (u32 *)malloc((FS_W * FS_H + FS_PAD) * sizeof(u32));
		fs_tmp  = (u32 *)malloc((FS_W * FS_H + FS_PAD) * sizeof(u32));
		ct      = (ct_slot_t *)calloc(CT_SLOTS, sizeof(ct_slot_t));
	}

	// Without the buffers there is no frost.
	if (!fs_blur || !fs_tmp || !ct)
	{
		fs_strength = 0;
		return;
	}

	for (u32 i = 0; i < CT_SLOTS; i++)
		ct[i].valid = false;

	extern void (*lv_draw_frost_cb)(const lv_area_t *, const lv_area_t *, uint16_t, uint8_t);
	lv_draw_frost_cb = _fill;

	if (!fs_strength)
		fs_valid = fs_backdrop = false;
	else if (!fs_task)
		fs_task = lv_task_create(_tick, FS_REFRESH_MS, LV_TASK_PRIO_LOW, NULL);
}

u8 gui_frost_tint_opa(void)
{
	return 25 + fs_strength * 20;
}

// Every entry the same, so it doesn't matter which one VIC picks.
static void _fill_table(u32 addr, u32 coeff)
{
	u32 word = coeff | (coeff << 10) | (coeff << 20);
	vu32 *table = (vu32 *)addr;

	for (u32 i = 0; i < VIC_FILTER_WORDS; i++)
		table[i] = word;
}

/* Filters a step from 0x60 to 0xA0 to see that the 10 tap filter works and how
 * VIC scales the coefficients. */
static bool _vic_calibrate(void)
{
	vu32 *src = (vu32 *)WP_SMALL_ADDR;
	vu32 *dst = (vu32 *)WP_BLUR_ADDR;
	u32 coeff = 26, left = 0, edge = 0;

	for (u32 y = 0; y < 64; y++)
		for (u32 x = 0; x < 64; x++)
			src[y * 64 + x] = x < 32 ? 0x60606060 : 0xA0A0A0A0;

	for (u32 attempt = 0; attempt < 4; attempt++)
	{
		_fill_table(FS_TABLE_LO, coeff);
		dst[32 * 64 + 4] = dst[32 * 64 + 31] = 0;
		__asm__ volatile("dsb sy" ::: "memory");

		if (vic_resize_begin())
			return false;
		int res = vic_resize(WP_SMALL_ADDR, 64, 64, WP_BLUR_ADDR, 64, 64, FS_TABLE_LO);
		if (vic_resize_end() || res)
			return false;

		left = dst[32 * 64 + 4] & 0xFF;
		edge = dst[32 * 64 + 31] & 0xFF;

		// Aim for a result that isn't clipped or too coarse.
		if (left >= 48 && left <= 144)
			break;

		coeff = left ? MIN(MAX(coeff * 96 / left, 1), 511) : MIN(coeff * 4, 511);
	}

	// The pixel next to the step must have picked up the bright side.
	if (left < 48 || left > 144 || edge < left + 8)
		return false;

	// The scale is a power of two, snap the measurement to it.
	u32 measured = coeff * 10 * 96 / left;
	fs_unity = 64;
	while (fs_unity < 4096 && measured > fs_unity * 3 / 2)
		fs_unity *= 2;

	_fill_table(FS_TABLE_LO, MIN(fs_unity / 10, 511));
	_fill_table(FS_TABLE_HI, MIN(fs_unity / 10 + 1, 511));
	__asm__ volatile("dsb sy" ::: "memory");

	return true;
}

// How each strength is built: passes at 640x360, then passes at 320x180. A
// pass at the smaller size is as wide as four at the larger one. Strengths 1
// and 2 stay at 640x360, the others end at 320x180.
static const u8 fs_levels[11][2] = {
	{ 0, 0 }, { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 0, 1 },
	{ 1, 1 }, { 2, 1 }, { 0, 2 }, { 1, 2 }, { 2, 2 }
};

static const u32 fs_buf[2] = { WP_SMALL_ADDR, WP_BLUR_ADDR };

// Runs 'passes' 10 tap passes on buffer 'cur' and returns where the result is.
static int _vic_passes(u32 *cur, u32 w, u32 h, u32 passes, u32 *gain)
{
	int res = 0;

	for (u32 i = 0; i < passes && !res; i++)
	{
		// Keep the total brightness gain close to 1.
		u32 up = *gain < 4096;
		*gain = *gain * ((fs_unity / 10 + up) * 10) / fs_unity;

		res = vic_resize(fs_buf[*cur], w, h, fs_buf[*cur ^ 1], w, h, up ? FS_TABLE_HI : FS_TABLE_LO);
		*cur ^= 1;
	}

	return res;
}

/* Shrinks and blurs a frame with VIC. Returns the address of the result and
 * its size, or 0. With 'full' the result is always FS_W x FS_H. */
static u32 _vic_blur(u32 frame, bool full, u32 *out_w, u32 *out_h)
{
	if (!fs_vic)
		fs_vic = _vic_calibrate() ? 1 : -1;

	if (fs_vic < 0 || vic_resize_begin())
		return 0;

	u32 passes = fs_levels[fs_strength][0], low_passes = fs_levels[fs_strength][1];
	u32 cur = 0, w = FS_W, h = FS_H, gain = 4096;

	int res = vic_resize(frame, 1280, 720, fs_buf[0], w, h, 0);
	if (!res)
		res = _vic_passes(&cur, w, h, passes, &gain);

	// The lowest strength has no passes, only a trip through the small size.
	if (!res && (fs_strength == 1 || fs_strength >= 3))
	{
		res = vic_resize(fs_buf[cur], w, h, fs_buf[cur ^ 1], w / 2, h / 2, 0);
		cur ^= 1;
		w /= 2;
		h /= 2;

		if (!res)
			res = _vic_passes(&cur, w, h, low_passes, &gain);

		if (!res && (full || fs_strength == 1))
		{
			res = vic_resize(fs_buf[cur], w, h, fs_buf[cur ^ 1], FS_W, FS_H, 0);
			cur ^= 1;
			w = FS_W;
			h = FS_H;
		}
	}

	res |= vic_resize_end();

	if (res)
		return 0;

	*out_w = w;
	*out_h = h;

	return fs_buf[cur];
}

/*
 * Backdrop: while a frosted object covers the screen, VIC composites the
 * blurred wallpaper under the UI itself. The UI only keeps the tint, so nothing
 * has to be redrawn when the wallpaper moves.
 */
static bool _covered(void)
{
	lv_obj_t *scr = lv_scr_act();
	lv_obj_t *obj = NULL;

	while ((obj = lv_obj_get_child(scr, obj)))
	{
		lv_style_t *style = lv_obj_get_style(obj);
		if (!style || style->frost != 1 || lv_obj_get_hidden(obj))
			continue;

		lv_area_t a;
		lv_obj_get_coords(obj, &a);
		if (a.x1 <= 0 && a.y1 <= 0 && a.x2 >= 1279 && a.y2 >= 719)
			return true;
	}

	return false;
}

// TEMPORARY: time spent on backdrop blurs since it was last asked for.
static u32 fs_time_us, fs_time_count;

u32 gui_frost_blur_us(void)
{
	u32 us = fs_time_count ? fs_time_us / fs_time_count : 0;
	fs_time_us = fs_time_count = 0;

	return us;
}

u32 gui_frost_backdrop(u32 frame, u32 *width, u32 *height)
{
	if (!frame || !fs_strength || !fs_backdrop || !_covered())
		return frame;

	if (frame != fs_bd_frame)
	{
		u32 start = get_tmr_us(); // TEMPORARY timing.
		fs_bd_addr = _vic_blur(frame, false, &fs_bd_w, &fs_bd_h);
		fs_time_us += get_tmr_us() - start;
		fs_time_count++;
		if (!fs_bd_addr)
			return frame;
		fs_bd_frame = frame;
	}

	*width = fs_bd_w;
	*height = fs_bd_h;

	return fs_bd_addr;
}

static void _backdrop_set(bool on)
{
	fs_backdrop = on;
	fs_bd_frame = 0;
	fs_last = 0;

	for (u32 i = 0; i < CT_SLOTS; i++)
		ct[i].valid = false;

	lv_obj_invalidate(lv_scr_act());
}

void gui_frost_backdrop_off(void)
{
	if (!fs_backdrop)
		return;

	// What is drawn without the layer needs a blur of its own again.
	gui_frost_capture(gui_wallpaper_frame());
	_backdrop_set(false);
}

bool gui_frost_capture(u32 frame)
{
	if (!frame || !fs_strength)
		return false;

	// The buffers of the backdrop get overwritten.
	fs_bd_frame = 0;

	u32 w, h;
	u32 small = _vic_blur(frame, true, &w, &h);
	if (!small)
		return false;

	memcpy(fs_blur, (const void *)small, FS_W * FS_H * sizeof(u32));
	fs_valid = true;

	return true;
}

static void _tick(void *unused)
{
	u32 frame = gui_wallpaper_frame();

	bool backdrop = fs_strength && frame && _covered();
	if (backdrop != fs_backdrop)
		_backdrop_set(backdrop);

	// The backdrop follows the wallpaper in the display path. Otherwise redraw
	// with every new wallpaper frame.
	if (!fs_backdrop && fs_strength && frame && frame != fs_last && gui_frost_capture(frame))
	{
		fs_last = frame;
		lv_obj_invalidate(lv_scr_act());
	}
}
