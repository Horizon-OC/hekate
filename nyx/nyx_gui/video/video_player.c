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

#include <stdio.h>
#include <string.h>

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/hwcontext.h>

#include "video_mem.h"
#include "video_player.h"

#define IO_SZ 0x10000

void gfx_printf(const char *fmt, ...);

static struct
{
	const uint8_t *data;
	uint32_t size, pos;

	AVFormatContext *fmt;
	AVIOContext *io;
	AVCodecContext *codec;
	AVPacket *packet;
	AVFrame *frame;
	int stream;
	int draining;
} v;

static const char *step;
static int step_err;

static int _check(const char *what, int err)
{
	step = what;
	step_err = err;
	return err;
}

static int _read(void *opaque, uint8_t *buf, int size)
{
	uint32_t left = v.size - v.pos;
	if (!left)
		return AVERROR_EOF;
	if ((uint32_t)size > left)
		size = left;

	memcpy(buf, v.data + v.pos, size);
	v.pos += size;
	return size;
}

static int64_t _seek(void *opaque, int64_t offset, int whence)
{
	whence &= ~AVSEEK_FORCE;

	if (whence == AVSEEK_SIZE)
		return v.size;
	if (whence == SEEK_CUR)
		offset += v.pos;
	else if (whence == SEEK_END)
		offset += v.size;

	if (offset < 0 || offset > v.size)
		return AVERROR(EINVAL);
	v.pos = offset;
	return offset;
}

static enum AVPixelFormat _get_format(AVCodecContext *ctx, const enum AVPixelFormat *formats)
{
	for (; *formats != AV_PIX_FMT_NONE; formats++)
		if (*formats == AV_PIX_FMT_ENVIDEO)
			return AV_PIX_FMT_ENVIDEO;

	// No software decoding.
	return AV_PIX_FMT_NONE;
}

static void _log(void *ptr, int level, const char *fmt, va_list args)
{
	static int lines;
	if (level > AV_LOG_WARNING || lines >= 8)
		return;

	char line[128];
	vsnprintf(line, sizeof(line), fmt, args);
	gfx_printf("av: %s", line);
	lines++;
}

static void _close_input(void)
{
	avformat_close_input(&v.fmt);
	if (v.io)
	{
		av_freep(&v.io->buffer);
		avio_context_free(&v.io);
	}
}

static int _open_input(void)
{
	v.pos = 0;

	uint8_t *buf = av_malloc(IO_SZ);
	if (!buf)
		return _check("memory", -1);
	v.io = avio_alloc_context(buf, IO_SZ, 0, NULL, _read, NULL, _seek);
	if (!v.io)
	{
		av_free(buf);
		return _check("memory", -1);
	}

	v.fmt = avformat_alloc_context();
	if (!v.fmt)
		return _check("memory", -1);
	v.fmt->pb = v.io;

	if (_check("container", avformat_open_input(&v.fmt, NULL, NULL, NULL)) < 0 ||
		_check("stream info", avformat_find_stream_info(v.fmt, NULL)) < 0)
		return -1;

	v.stream = _check("video stream", av_find_best_stream(v.fmt, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0));
	return v.stream < 0 ? -1 : 0;
}

void video_close(void)
{
	av_frame_free(&v.frame);
	av_packet_free(&v.packet);
	avcodec_free_context(&v.codec);
	_close_input();
	memset(&v, 0, sizeof(v));
}

int video_open(const uint8_t *data, uint32_t size, uint32_t *fps)
{
	nyxff_reset();
	memset(&v, 0, sizeof(v));
	v.data = data;
	v.size = size;
	av_log_set_callback(_log);

	if (_open_input())
		goto fail;

	const AVStream *stream = v.fmt->streams[v.stream];
	const AVCodec *codec = avcodec_find_decoder(stream->codecpar->codec_id);
	if (!codec)
	{
		_check("codec", stream->codecpar->codec_id);
		goto fail;
	}

	v.codec  = avcodec_alloc_context3(codec);
	v.packet = av_packet_alloc();
	v.frame  = av_frame_alloc();
	if (!v.codec || !v.packet || !v.frame ||
		_check("parameters", avcodec_parameters_to_context(v.codec, stream->codecpar)) < 0)
		goto fail;

	v.codec->get_format   = _get_format;
	v.codec->thread_count = 1;
	if (_check("nvdec", av_hwdevice_ctx_create(&v.codec->hw_device_ctx, AV_HWDEVICE_TYPE_ENVIDEO, NULL, NULL, 0)) < 0 ||
		_check("decoder", avcodec_open2(v.codec, codec, NULL)) < 0)
		goto fail;

	AVRational rate = av_guess_frame_rate(v.fmt, v.fmt->streams[v.stream], NULL);
	*fps = rate.num > 0 && rate.den > 0 ? (rate.num + rate.den / 2) / rate.den : 30;
	if (!*fps || *fps > 60)
		*fps = 30;

	return 0;

fail:
	gfx_printf("video: cannot open: %s %d (%d bytes)\n", step, step_err, v.size);
	video_close();
	return -1;
}

int video_next(video_frame_t *out)
{
	if (!v.codec)
		return -1;

	av_frame_unref(v.frame);

	int errors = 0, restarts = 0;
	for (int i = 0; i < 256 && errors < 8; i++)
	{
		int err = avcodec_receive_frame(v.codec, v.frame);
		if (!err)
		{
			const AVFrame *f = v.frame;
			if (f->format != AV_PIX_FMT_ENVIDEO || !f->hw_frames_ctx ||
				((AVHWFramesContext *)f->hw_frames_ctx->data)->sw_format != AV_PIX_FMT_NV12)
				return -1;

			out->y              = f->data[0];
			out->uv             = f->data[1];
			out->width          = f->width;
			out->height         = f->height;
			out->pitch          = f->linesize[0];
			out->surface_height = (f->data[1] - f->data[0]) / f->linesize[0];
			return 0;
		}

		if (err == AVERROR_EOF)
		{
			if (restarts++)
				return -1;
			avcodec_flush_buffers(v.codec);
			_close_input();
			if (_open_input())
				return -1;
			v.draining = 0;
			continue;
		}

		if (err != AVERROR(EAGAIN))
			errors++;
		if (v.draining)
			continue;

		if (av_read_frame(v.fmt, v.packet) < 0)
		{
			v.draining = 1;
			avcodec_send_packet(v.codec, NULL);
			continue;
		}
		if (v.packet->stream_index == v.stream && avcodec_send_packet(v.codec, v.packet) < 0)
			errors++;
		av_packet_unref(v.packet);
	}

	return -1;
}
