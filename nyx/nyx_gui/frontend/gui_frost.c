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

#include <string.h>

#include <bdk.h>
#include <libs/lvgl/lvgl.h>
#include <libs/lvgl/lv_core/lv_vdb.h>

#include "gui_frost.h"

#define FS_SCALE 4
#define FS_W     (1280 / FS_SCALE)
#define FS_H     (720 / FS_SCALE)

// Wallpaper blur.
static u32  fs_blur[FS_W * FS_H];
static u32  fs_tmp[FS_W * FS_H];
static u32  fs_row[FS_W];
static bool fs_valid;

// Blur of what is drawn under a popup, as premultiplied color and coverage.
// Several popups can be open at once, each keeps its own copy.
#define CT_SLOTS 3

typedef struct
{
	u32 rgb[FS_W * FS_H];
	u8  a[FS_W * FS_H];
	lv_area_t key;  // The popup's coordinates.
	lv_area_t area; // The part of it on screen.
	u32 w, h;
	bool valid;
} ct_slot_t;

static ct_slot_t ct[CT_SLOTS];
static u32  ct_next;
static u32  ct_tmp[FS_W * FS_H];
static u8   ct_atmp[FS_W * FS_H];
static u32  ct_row[FS_W];
static u32  ct_arow[FS_W];

static u32 fs_strength;

static inline u32 _lerp(u32 a, u32 b, u32 w)
{
	u32 rb = ((a & 0x00FF00FF) * (256 - w) + (b & 0x00FF00FF) * w) >> 8;
	u32 g  = ((a & 0x0000FF00) * (256 - w) + (b & 0x0000FF00) * w) >> 8;

	return (rb & 0x00FF00FF) | (g & 0x0000FF00);
}

static inline u32 _scale(u32 a, u32 f)
{
	u32 rb = ((a & 0x00FF00FF) * f) >> 8;
	u32 g  = ((a & 0x0000FF00) * f) >> 8;

	return (rb & 0x00FF00FF) | (g & 0x0000FF00);
}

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

// 3x3 box blurs, the result is left in 'a'.
static void _blur_rgb(u32 *a, u32 *b, s32 w, s32 h)
{
	u32 *in = a, *out = b;

	for (u32 pass = 0; pass < _passes(); pass++)
	{
		for (s32 j = 0; j < h; j++)
		{
			for (s32 i = 0; i < w; i++)
			{
				u32 rb = 0, g = 0;
				for (s32 dy = -1; dy <= 1; dy++)
				{
					s32 yy = j + dy;
					yy = yy < 0 ? 0 : (yy >= h ? h - 1 : yy);
					for (s32 dx = -1; dx <= 1; dx++)
					{
						s32 xx = i + dx;
						xx = xx < 0 ? 0 : (xx >= w ? w - 1 : xx);
						u32 p = in[yy * w + xx];
						rb += p & 0x00FF00FF;
						g  += p & 0x0000FF00;
					}
				}
				// Lanes hold a sum of nine values; divide per lane.
				out[j * w + i] = (((rb >> 16) / 9) << 16) | (((g >> 8) / 9) << 8) | ((rb & 0xFFFF) / 9);
			}
		}
		u32 *t = in; in = out; out = t;
	}

	if (in != a)
		memcpy(a, in, w * h * sizeof(u32));
}

static void _blur_a(u8 *a, u8 *b, s32 w, s32 h)
{
	u8 *in = a, *out = b;

	for (u32 pass = 0; pass < _passes(); pass++)
	{
		for (s32 j = 0; j < h; j++)
		{
			for (s32 i = 0; i < w; i++)
			{
				u32 sum = 0;
				for (s32 dy = -1; dy <= 1; dy++)
				{
					s32 yy = j + dy;
					yy = yy < 0 ? 0 : (yy >= h ? h - 1 : yy);
					for (s32 dx = -1; dx <= 1; dx++)
					{
						s32 xx = i + dx;
						xx = xx < 0 ? 0 : (xx >= w ? w - 1 : xx);
						sum += in[yy * w + xx];
					}
				}
				out[j * w + i] = sum / 9;
			}
		}
		u8 *t = in; in = out; out = t;
	}

	if (in != a)
		memcpy(a, in, w * h);
}

static inline void _axis(s32 pos, s32 max, u32 *i0, u32 *i1, u32 *w)
{
	s32 f = pos * (256 / FS_SCALE) - 128;
	u32 a = 0, wt = 0;
	if (f > 0)
	{
		a = f >> 8;
		wt = f & 255;
	}
	u32 b = a + 1;
	if (b >= (u32)max)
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

static inline lv_coord_t _inset(const lv_area_t *coords, uint16_t radius, lv_coord_t y)
{
	if (!radius)
		return 0;

	lv_coord_t d = MIN(y - coords->y1, coords->y2 - y);
	if (d >= radius)
		return 0;

	lv_coord_t r = radius;

	return r - (lv_coord_t)_isqrt(r * r - (r - d) * (r - d));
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

	for (s32 j = 0; j < sh; j++)
	{
		for (s32 i = 0; i < sw; i++)
		{
			u32 rb = 0, g = 0, al = 0;
			for (u32 s = 0; s < 4; s++)
			{
				s32 x = i * FS_SCALE + FS_SCALE / 4 + (s & 1) * (FS_SCALE / 2);
				s32 y = j * FS_SCALE + FS_SCALE / 4 + (s >> 1) * (FS_SCALE / 2);
				x = MIN(x, w - 1);
				y = MIN(y, h - 1);

				u32 p = vdb->buf[(a.y1 + y - vdb->area.y1) * vw + (a.x1 + x - vdb->area.x1)].full;
				u32 alpha = p >> 24;
				u32 f = alpha + (alpha >> 7);
				rb += _scale(p & 0x00FF00FF, f) & 0x00FF00FF;
				g  += _scale(p & 0x0000FF00, f) & 0x0000FF00;
				al += alpha;
			}
			slot->rgb[j * sw + i] = ((rb >> 2) & 0x00FF00FF) | ((g >> 2) & 0x0000FF00);
			slot->a[j * sw + i] = al >> 2;
		}
	}

	_blur_rgb(slot->rgb, ct_tmp, sw, sh);
	_blur_a(slot->a, ct_atmp, sw, sh);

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
		u32 v0, v1, wy;
		_axis(y, FS_H, &v0, &v1, &wy);
		for (u32 i = 0; i < FS_W; i++)
			fs_row[i] = _lerp(fs_blur[v0 * FS_W + i], fs_blur[v1 * FS_W + i], wy);

		lv_coord_t inset = _inset(coords, radius, y);
		lv_coord_t xs = MAX(area.x1, coords->x1 + inset), xe = MIN(area.x2, coords->x2 - inset);

		lv_color_t *dst = vdb->buf + (u32)(y - vdb->area.y1) * vw - vdb->area.x1;
		for (lv_coord_t x = xs; x <= xe; x++)
		{
			u32 u0, u1, wx;
			_axis(x, FS_W, &u0, &u1, &wx);
			dst[x].full = 0xFF000000 | _lerp(fs_row[u0], fs_row[u1], wx);
		}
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

	const lv_area_t *ct_area = &slot->area;
	lv_coord_t vw = lv_area_get_width(&vdb->area);
	s32 sw = slot->w, sh = slot->h;

	for (lv_coord_t y = area.y1; y <= area.y2; y++)
	{
		u32 v0, v1, wy;
		_axis(y, FS_H, &v0, &v1, &wy);
		if (fs_valid)
			for (u32 i = 0; i < FS_W; i++)
				fs_row[i] = _lerp(fs_blur[v0 * FS_W + i], fs_blur[v1 * FS_W + i], wy);

		u32 c0, c1, cy;
		_axis(y - ct_area->y1, sh, &c0, &c1, &cy);
		for (s32 i = 0; i < sw; i++)
		{
			ct_row[i] = _lerp(slot->rgb[c0 * sw + i], slot->rgb[c1 * sw + i], cy);
			ct_arow[i] = (slot->a[c0 * sw + i] * (256 - cy) + slot->a[c1 * sw + i] * cy) >> 8;
		}

		lv_coord_t inset = _inset(coords, radius, y);
		lv_coord_t xs = MAX(area.x1, coords->x1 + inset), xe = MIN(area.x2, coords->x2 - inset);

		lv_color_t *dst = vdb->buf + (u32)(y - vdb->area.y1) * vw - vdb->area.x1;
		for (lv_coord_t x = xs; x <= xe; x++)
		{
			u32 u0, u1, wx;
			_axis(x - ct_area->x1, sw, &u0, &u1, &wx);
			u32 c = _lerp(ct_row[u0], ct_row[u1], wx);
			u32 a = (ct_arow[u0] * (256 - wx) + ct_arow[u1] * wx) >> 8;
			a += a >> 7;

			if (a < 256 && fs_valid)
			{
				u32 q0, q1, qx;
				_axis(x, FS_W, &q0, &q1, &qx);
				c += _scale(_lerp(fs_row[q0], fs_row[q1], qx), 256 - a);
			}
			dst[x].full = 0xFF000000 | c;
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

	// A few samples from every block are plenty for a blur.
	for (u32 j = 0; j < FS_H; j++)
	{
		for (u32 i = 0; i < FS_W; i++)
		{
			u32 rb = 0, g = 0;
			for (u32 s = 0; s < 4; s++)
			{
				u32 x = i * FS_SCALE + FS_SCALE / 4 + (s & 1) * (FS_SCALE / 2);
				u32 y = j * FS_SCALE + FS_SCALE / 4 + (s >> 1) * (FS_SCALE / 2);
				u32 p = src[y * 1280 + x];
				rb += p & 0x00FF00FF;
				g  += p & 0x0000FF00;
			}
			// Each lane holds a sum of four values, shift and mask back to 8 bits.
			fs_blur[j * FS_W + i] = ((rb >> 2) & 0x00FF00FF) | ((g >> 2) & 0x0000FF00);
		}
	}

	_blur_rgb(fs_blur, fs_tmp, FS_W, FS_H);

	fs_valid = true;

	return true;
}
