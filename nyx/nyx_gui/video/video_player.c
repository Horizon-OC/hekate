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
	video_read_t read; // Used instead of data.
	uint64_t size, pos;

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

static int _read_at(uint64_t *pos, uint8_t *buf, int size)
{
	uint64_t left = v.size - *pos;
	if (!left)
		return AVERROR_EOF;
	if ((uint64_t)size > left)
		size = left;

	if (v.read)
	{
		size = v.read(buf, *pos, size);
		if (size <= 0)
			return AVERROR(EIO);
	}
	else
		memcpy(buf, v.data + *pos, size);

	*pos += size;
	return size;
}

static int _read(void *opaque, uint8_t *buf, int size)
{
	return _read_at(&v.pos, buf, size);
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

	if (offset < 0 || (uint64_t)offset > v.size)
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

static AVRational _frame_rate(void);

static int _open(const uint8_t *data, video_read_t read, uint64_t size, uint32_t *fps)
{
	nyxff_reset();
	memset(&v, 0, sizeof(v));
	v.data = data;
	v.read = read;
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

	AVRational rate = _frame_rate();
	*fps = av_rescale(rate.num, 1000, rate.den);
	if (!*fps || *fps > 60500)
		*fps = 30000;

	return 0;

fail:
	gfx_printf("video: cannot open: %s %d (%d KiB)\n", step, step_err, (int)(v.size >> 10));
	video_close();
	return -1;
}

int video_open(const uint8_t *data, uint32_t size, uint32_t *fps)
{
	return _open(data, NULL, size, fps);
}

int video_open_stream(video_read_t read, uint64_t size, uint32_t *fps)
{
	return _open(NULL, read, size, fps);
}

static AVRational _frame_rate(void)
{
	// The average keeps a variable rate video the right length.
	AVRational rate = v.fmt->streams[v.stream]->avg_frame_rate;
	if (rate.num <= 0 || rate.den <= 0)
		rate = av_guess_frame_rate(v.fmt, v.fmt->streams[v.stream], NULL);
	if (rate.num <= 0 || rate.den <= 0)
		rate = (AVRational){ 30, 1 };

	return rate;
}

static uint32_t _frame_index(int64_t pts)
{
	const AVStream *stream = v.fmt->streams[v.stream];
	if (pts == AV_NOPTS_VALUE)
		return 0;
	if (stream->start_time != AV_NOPTS_VALUE)
		pts -= stream->start_time;
	if (pts < 0)
		return 0;

	return av_rescale_q(pts, stream->time_base, av_inv_q(_frame_rate()));
}

uint32_t video_frames(void)
{
	if (!v.fmt)
		return 0;

	int64_t frames = v.fmt->streams[v.stream]->nb_frames;
	if (frames <= 0 && v.fmt->duration > 0)
	{
		AVRational rate = _frame_rate();
		frames = av_rescale(v.fmt->duration, rate.num, (int64_t)rate.den * AV_TIME_BASE);
	}

	return frames > 0 ? frames : 0;
}

int video_seek(uint32_t frame)
{
	if (!v.codec)
		return -1;

	const AVStream *stream = v.fmt->streams[v.stream];
	int64_t ts = av_rescale_q(frame, av_inv_q(_frame_rate()), stream->time_base);
	if (stream->start_time != AV_NOPTS_VALUE)
		ts += stream->start_time;

	if (av_seek_frame(v.fmt, v.stream, ts, AVSEEK_FLAG_BACKWARD) < 0)
		return -1;

	avcodec_flush_buffers(v.codec);
	av_frame_unref(v.frame);
	v.draining = 0;

	return 0;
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
			out->index          = _frame_index(f->best_effort_timestamp);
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

/*
 * Audio has a demuxer of its own over the same file, so that it can run ahead
 * of the picture.
 */
static struct
{
	uint64_t pos;

	AVFormatContext *fmt;
	AVIOContext *io;
	AVCodecContext *codec;
	AVPacket *packet;
	AVFrame *frame;
	int stream;
	int draining;
	int done;
	int used; // Samples of the frame already handed out.
	int seeking;
	int64_t target;
} a;

static int _audio_read(void *opaque, uint8_t *buf, int size)
{
	return _read_at(&a.pos, buf, size);
}

static int64_t _audio_seek(void *opaque, int64_t offset, int whence)
{
	whence &= ~AVSEEK_FORCE;

	if (whence == AVSEEK_SIZE)
		return v.size;
	if (whence == SEEK_CUR)
		offset += a.pos;
	else if (whence == SEEK_END)
		offset += v.size;

	if (offset < 0 || (uint64_t)offset > v.size)
		return AVERROR(EINVAL);
	a.pos = offset;
	return offset;
}

void video_audio_close(void)
{
	av_frame_free(&a.frame);
	av_packet_free(&a.packet);
	avcodec_free_context(&a.codec);
	avformat_close_input(&a.fmt);
	if (a.io)
	{
		av_freep(&a.io->buffer);
		avio_context_free(&a.io);
	}
	memset(&a, 0, sizeof(a));
}

int video_audio_open(uint32_t fps, uint32_t *rate, uint32_t *length_ms)
{
	memset(&a, 0, sizeof(a));
	if (!v.fmt || !fps)
		return -1;

	uint8_t *buf = av_malloc(IO_SZ);
	if (!buf)
		return -1;
	a.io = avio_alloc_context(buf, IO_SZ, 0, NULL, _audio_read, NULL, _audio_seek);
	if (!a.io)
	{
		av_free(buf);
		return -1;
	}

	a.fmt = avformat_alloc_context();
	if (!a.fmt)
		goto fail;
	a.fmt->pb = a.io;

	if (avformat_open_input(&a.fmt, NULL, NULL, NULL) < 0 ||
		avformat_find_stream_info(a.fmt, NULL) < 0)
		goto fail;

	const AVCodec *codec = NULL;
	a.stream = av_find_best_stream(a.fmt, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
	if (a.stream < 0 || !codec)
		goto fail;

	for (unsigned int i = 0; i < a.fmt->nb_streams; i++)
		if ((int)i != a.stream)
			a.fmt->streams[i]->discard = AVDISCARD_ALL;

	a.codec  = avcodec_alloc_context3(codec);
	a.packet = av_packet_alloc();
	a.frame  = av_frame_alloc();
	if (!a.codec || !a.packet || !a.frame ||
		avcodec_parameters_to_context(a.codec, a.fmt->streams[a.stream]->codecpar) < 0)
		goto fail;

	a.codec->thread_count = 1;
	if (avcodec_open2(a.codec, codec, NULL) < 0 || a.codec->sample_rate < 8000)
		goto fail;

	switch (a.codec->sample_fmt)
	{
	case AV_SAMPLE_FMT_U8:  case AV_SAMPLE_FMT_U8P:
	case AV_SAMPLE_FMT_S16: case AV_SAMPLE_FMT_S16P:
	case AV_SAMPLE_FMT_S32: case AV_SAMPLE_FMT_S32P:
	case AV_SAMPLE_FMT_FLT: case AV_SAMPLE_FMT_FLTP:
		break;
	default:
		goto fail;
	}

	// The picture runs at a constant fps, so its loop is measured in frames.
	const AVStream *video = v.fmt->streams[v.stream];
	int64_t frames = video->nb_frames;
	if (frames <= 0 && v.fmt->duration > 0)
	{
		AVRational real = _frame_rate();
		frames = av_rescale(v.fmt->duration, real.num, (int64_t)real.den * AV_TIME_BASE);
	}
	if (frames <= 0)
		goto fail;

	*rate = a.codec->sample_rate;
	*length_ms = frames * 1000000 / fps;
	return 0;

fail:
	video_audio_close();
	return -1;
}

int video_audio_seek(uint64_t ms)
{
	if (!a.codec)
		return -1;

	const AVStream *stream = a.fmt->streams[a.stream];
	int64_t ts = av_rescale_q(ms, (AVRational){ 1, 1000 }, stream->time_base);
	if (stream->start_time != AV_NOPTS_VALUE)
		ts += stream->start_time;

	if (av_seek_frame(a.fmt, a.stream, ts, AVSEEK_FLAG_BACKWARD) < 0)
		return -1;

	avcodec_flush_buffers(a.codec);
	av_frame_unref(a.frame);
	a.used = 0;
	a.done = 0;
	a.draining = 0;
	a.seeking = 1;
	a.target = ts;

	return 0;
}

// A seek lands before its target, what comes before that is dropped.
static void _audio_skip(void)
{
	int64_t pts = a.frame->best_effort_timestamp;
	int64_t skip = 0;
	if (pts != AV_NOPTS_VALUE)
		skip = av_rescale_q(a.target - pts, a.fmt->streams[a.stream]->time_base,
			(AVRational){ 1, a.codec->sample_rate });

	if (skip >= a.frame->nb_samples)
	{
		a.used = a.frame->nb_samples;
		return;
	}

	a.used = skip > 0 ? skip : 0;
	a.seeking = 0;
}

static int16_t _sample(const AVFrame *f, int ch, int i)
{
	int planar = av_sample_fmt_is_planar(f->format);
	const uint8_t *data = f->extended_data[planar ? ch : 0];
	int n = planar ? i : i * f->ch_layout.nb_channels + ch;

	switch (av_get_packed_sample_fmt(f->format))
	{
	case AV_SAMPLE_FMT_U8:
		return (data[n] - 128) << 8;
	case AV_SAMPLE_FMT_S16:
		return ((const int16_t *)data)[n];
	case AV_SAMPLE_FMT_S32:
		return ((const int32_t *)data)[n] >> 16;
	default:
	{
		float s = ((const float *)data)[n] * 32767.0f;
		return s > 32767.0f ? 32767 : s < -32768.0f ? -32768 : (int16_t)s;
	}
	}
}

uint32_t video_audio_read(int16_t *out, uint32_t max)
{
	uint32_t got = 0;
	int errors = 0;

	while (a.codec && !a.done && got < max && errors < 64)
	{
		const AVFrame *f = a.frame;
		if (a.used < f->nb_samples)
		{
			int channels = f->ch_layout.nb_channels;
			for (; a.used < f->nb_samples && got < max; a.used++, got++)
			{
				int32_t l = _sample(f, 0, a.used);
				int32_t r = channels > 1 ? _sample(f, 1, a.used) : l;
				if (channels >= 6)
				{
					// 5.1: fold the center in, where the voices are.
					int32_t c = _sample(f, 2, a.used);
					l = (l * 2 + c) / 3;
					r = (r * 2 + c) / 3;
				}
				out[got * 2]     = l;
				out[got * 2 + 1] = r;
			}
			continue;
		}

		av_frame_unref(a.frame);
		a.used = 0;

		int err = avcodec_receive_frame(a.codec, a.frame);
		if (!err)
		{
			if (a.seeking)
				_audio_skip();
			continue;
		}
		if (err == AVERROR_EOF)
		{
			a.done = 1;
			break;
		}
		if (err != AVERROR(EAGAIN))
			errors++;
		if (a.draining)
		{
			errors++;
			continue;
		}

		if (av_read_frame(a.fmt, a.packet) < 0)
		{
			a.draining = 1;
			avcodec_send_packet(a.codec, NULL);
			continue;
		}
		if (a.packet->stream_index == a.stream && avcodec_send_packet(a.codec, a.packet) < 0)
			errors++;
		av_packet_unref(a.packet);
	}

	return got;
}
