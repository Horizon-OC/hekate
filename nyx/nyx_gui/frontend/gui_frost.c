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
#define FS_SCALE 4
#define FS_W     (1280 / FS_SCALE)
#define FS_H     (720 / FS_SCALE)
#define FS_PAD   8

// Wallpaper blur.
static u32  fs_blur[FS_W * FS_H + FS_PAD];
static u32  fs_tmp[FS_W * FS_H + FS_PAD];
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

static ct_slot_t ct[CT_SLOTS];
static u32 ct_next;

// Scratch rows.
static u32 sp_w[FS_W + FS_PAD];
static u32 sp_c[FS_W + FS_PAD];
static u32 up_w[FS_W * FS_SCALE + 2 * FS_SCALE + FS_PAD];
static u32 up_c[FS_W * FS_SCALE + 2 * FS_SCALE + FS_PAD];
static u32 line[FS_W + 4 * FS_PAD];

static u32 fs_strength;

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

static inline uint8x16_t _121(uint8x16_t l, uint8x16_t c, uint8x16_t r)
{
	// (l + 2c + r) / 4. One average rounds up and the other down, so it does not drift.
	return vhaddq_u8(vrhaddq_u8(l, r), c);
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

// Blurs the w x h image 'a' in place, 'b' is scratch. Vectors may run past
// a row; the next row overwrites that and the buffers are padded at the end.
static void _blur(u32 *a, u32 *b, u32 w, u32 h)
{
	u32 bytes = w * 4;
	u32 passes = _passes();

	while (passes)
	{
		bool five = passes >= 2;
		passes -= five ? 2 : 1;

		for (u32 j = 0; j < h; j++)
		{
			// Two pixels of padding on each side, copies of the edge.
			u32 *row = a + j * w;
			line[0] = line[1] = row[0];
			memcpy(line + 2, row, bytes);
			for (u32 k = w + 2; k < w + 2 + 6; k++)
				line[k] = row[w - 1];

			const u8 *l = (const u8 *)line;
			u8 *out = (u8 *)(b + j * w);
			if (five)
				for (u32 i = 0; i < bytes; i += 16)
					vst1q_u8(out + i, _14641(vld1q_u8(l + i), vld1q_u8(l + i + 4), vld1q_u8(l + i + 8),
						vld1q_u8(l + i + 12), vld1q_u8(l + i + 16)));
			else
				for (u32 i = 0; i < bytes; i += 16)
					vst1q_u8(out + i, _121(vld1q_u8(l + i + 4), vld1q_u8(l + i + 8), vld1q_u8(l + i + 12)));
		}

		for (u32 j = 0; j < h; j++)
		{
			u32 jm1 = j ? j - 1 : 0, jp1 = j + 1 < h ? j + 1 : h - 1;
			const u8 *p1 = (const u8 *)(b + jm1 * w);
			const u8 *c  = (const u8 *)(b + j * w);
			const u8 *n1 = (const u8 *)(b + jp1 * w);
			u8 *out = (u8 *)(a + j * w);

			if (five)
			{
				const u8 *p2 = (const u8 *)(b + (j > 1 ? j - 2 : 0) * w);
				const u8 *n2 = (const u8 *)(b + (j + 2 < h ? j + 2 : h - 1) * w);
				for (u32 i = 0; i < bytes; i += 16)
					vst1q_u8(out + i, _14641(vld1q_u8(p2 + i), vld1q_u8(p1 + i), vld1q_u8(c + i),
						vld1q_u8(n1 + i), vld1q_u8(n2 + i)));
			}
			else
				for (u32 i = 0; i < bytes; i += 16)
					vst1q_u8(out + i, _121(vld1q_u8(p1 + i), vld1q_u8(c + i), vld1q_u8(n1 + i)));
		}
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

// Grows 'groups' groups of FS_SCALE pixels, the first starting at 4 * m0 + 2.
static void _up(u32 *dst, const u32 *sp, s32 m0, u32 groups)
{
	static const u8 wt[16] = { 0, 0, 0, 0, 64, 64, 64, 64, 128, 128, 128, 128, 192, 192, 192, 192 };
	static const u8 iw[16] = { 255, 255, 255, 255, 192, 192, 192, 192, 128, 128, 128, 128, 64, 64, 64, 64 };
	uint8x16_t w = vld1q_u8(wt), iv = vld1q_u8(iw);

	const u32 *src = sp + m0 + 1;
	u8 *out = (u8 *)dst;
	uint8x8_t wl = vget_low_u8(w), wh = vget_high_u8(w), il = vget_low_u8(iv), ih = vget_high_u8(iv);
	uint8x8_t s0 = vreinterpret_u8_u32(vdup_n_u32(src[0]));

	for (u32 g = 0; g < groups; g++, out += 16)
	{
		uint8x8_t s1 = vreinterpret_u8_u32(vdup_n_u32(src[g + 1]));
		uint16x8_t lo = vmlal_u8(vmull_u8(s0, il), s1, wl);
		uint16x8_t hi = vmlal_u8(vmull_u8(s0, ih), s1, wh);
		vst1q_u8(out, vcombine_u8(vshrn_n_u16(lo, 8), vshrn_n_u16(hi, 8)));
		s0 = s1;
	}
}

static inline void _axis(s32 pos, u32 max, u32 *i0, u32 *i1, u32 *w)
{
	// Small pixel centers are at 4 * i + 2.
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
	*m0 = (xs - 2) >> 2;
	*groups = ((xe - 2) >> 2) - *m0 + 1;
	*skip = xs - (4 * *m0 + 2);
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
		s32 y0 = MIN(j * FS_SCALE + FS_SCALE / 4, h - 1);
		s32 y1 = MIN(j * FS_SCALE + FS_SCALE * 3 / 4, h - 1);
		const u32 *r0 = (const u32 *)vdb->buf + (a.y1 + y0 - vdb->area.y1) * vw + (a.x1 - vdb->area.x1);
		const u32 *r1 = (const u32 *)vdb->buf + (a.y1 + y1 - vdb->area.y1) * vw + (a.x1 - vdb->area.x1);
		u32 *out = slot->px + j * sw;
		s32 i = 0;

		// Four blocks at a time while all sixteen pixels are inside the popup.
		for (; i * FS_SCALE + 4 * FS_SCALE <= w; i += 4)
		{
			uint32x4x4_t p = vld4q_u32((const uint32_t *)(r0 + i * FS_SCALE));
			uint32x4x4_t q = vld4q_u32((const uint32_t *)(r1 + i * FS_SCALE));
			uint8x16_t v[4] = {
				vreinterpretq_u8_u32(p.val[1]), vreinterpretq_u8_u32(p.val[3]),
				vreinterpretq_u8_u32(q.val[1]), vreinterpretq_u8_u32(q.val[3])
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
				s32 x = MIN(i * FS_SCALE + FS_SCALE / 4 + (s & 1) * (FS_SCALE / 2), w - 1);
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

static void _fill_wallpaper(const lv_area_t *coords, const lv_area_t *mask, uint16_t radius)
{
	lv_area_t area;
	lv_vdb_t *vdb;

	if (!fs_valid || !_clip(coords, mask, &area, &vdb))
		return;

	lv_coord_t vw = lv_area_get_width(&vdb->area);

	for (lv_coord_t y = area.y1; y <= area.y2; y++)
	{
		lv_coord_t xs, xe;
		_span(coords, radius, y, &area, &xs, &xe);
		if (xe < xs)
			continue;

		s32 m0, skip;
		u32 groups;
		_groups(xs, xe, &m0, &groups, &skip);

		u32 v0, v1, wy;
		_axis(y, FS_H, &v0, &v1, &wy);
		_prep(sp_w, fs_blur + v0 * FS_W, fs_blur + v1 * FS_W, wy, FS_W, m0, m0 + groups);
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
		_prep(sp_c, slot->px + c0 * sw, slot->px + c1 * sw, cy, sw, mc, mc + groups_c);
		_up(up_c, sp_c, mc, groups_c);

		u32 count = xe - xs + 1;
		lv_color_t *dst = vdb->buf + (u32)(y - vdb->area.y1) * vw + (xs - vdb->area.x1);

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
		_prep(sp_w, fs_blur + v0 * FS_W, fs_blur + v1 * FS_W, wy, FS_W, mw, mw + groups_w);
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

static u32 fs_last;

static lv_task_t *fs_task;

static void _tick(void *unused)
{
	// Redraw with every new wallpaper frame.
	u32 frame = gui_wallpaper_frame();
	if (fs_strength && frame && frame != fs_last && gui_frost_capture(frame))
	{
		fs_last = frame;
		lv_obj_invalidate(lv_scr_act());
	}
}

void gui_frost_set_strength(u32 strength)
{
	fs_strength = MIN(strength, 10);
	fs_last = 0;
	for (u32 i = 0; i < CT_SLOTS; i++)
		ct[i].valid = false;

	extern void (*lv_draw_frost_cb)(const lv_area_t *, const lv_area_t *, uint16_t, uint8_t);
	lv_draw_frost_cb = _fill;

	if (!fs_strength)
		fs_valid = false;
	else if (!fs_task)
		fs_task = lv_task_create(_tick, FS_REFRESH_MS, LV_TASK_PRIO_LOW, NULL);
}

u8 gui_frost_tint_opa(void)
{
	return 25 + fs_strength * 20;
}

bool gui_frost_capture(u32 frame)
{
	if (!frame || !fs_strength)
		return false;

	const u32 *src = (const u32 *)frame;

	// Four samples from every block (pixels 1 and 3 of two rows) are plenty for a blur.
	for (u32 j = 0; j < FS_H; j++)
	{
		const u32 *r0 = src + (j * FS_SCALE + FS_SCALE / 4) * 1280;
		const u32 *r1 = src + (j * FS_SCALE + FS_SCALE * 3 / 4) * 1280;
		u32 *out = fs_blur + j * FS_W;

		// Four blocks at a time, de-interleaved so each vector holds one pixel position.
		for (u32 i = 0; i < FS_W; i += 4)
		{
			uint32x4x4_t a = vld4q_u32((const uint32_t *)(r0 + i * FS_SCALE));
			uint32x4x4_t b = vld4q_u32((const uint32_t *)(r1 + i * FS_SCALE));
			uint8x16_t top = vrhaddq_u8(vreinterpretq_u8_u32(a.val[1]), vreinterpretq_u8_u32(a.val[3]));
			uint8x16_t bot = vrhaddq_u8(vreinterpretq_u8_u32(b.val[1]), vreinterpretq_u8_u32(b.val[3]));
			vst1q_u8((u8 *)(out + i), vhaddq_u8(top, bot));
		}
	}

	_blur(fs_blur, fs_tmp, FS_W, FS_H);

	fs_valid = true;

	return true;
}
