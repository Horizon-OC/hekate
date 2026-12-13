#!/usr/bin/env python3
import argparse
import os
import struct
import subprocess
import sys

WIDTH, HEIGHT = 1280, 720
NV12_SIZE = WIDTH * HEIGHT * 3 // 2
ALIGNMENT = 4096
STRIDE = (NV12_SIZE + ALIGNMENT - 1) // ALIGNMENT * ALIGNMENT
RAM_SIZE = 0x50000000


def header(fps, frames):
    data = struct.pack('<4s6I', b'NXWP', 1, WIDTH, HEIGHT, fps, frames, STRIDE)
    return data.ljust(ALIGNMENT, b'\0')


def encode_av1(args, limit, video):
    fast_decode = ('enable-restoration=0:enable-cdef=0:enable-obmc=0:'
                   'enable-global-motion=0:enable-warped-motion=0')
    partial = args.output + '.part'
    result = subprocess.run(
        ['ffmpeg', '-v', 'error', '-y', '-i', args.input, *limit, '-an', '-vf', video,
         '-pix_fmt', 'yuv420p', '-c:v', 'libaom-av1', '-b:v', args.bitrate, '-cpu-used', '6',
         '-row-mt', '1', '-tiles', '2x1', '-g', str(args.fps * 5), '-aom-params', fast_decode, '-f', 'ivf', partial])
    if result.returncode:
        if os.path.exists(partial):
            os.remove(partial)
        sys.exit('ffmpeg failed')
    os.replace(partial, args.output)
    print(f'{args.output}: {os.path.getsize(args.output) / 2**20:.1f} MiB')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('input')
    parser.add_argument('output', nargs='?', default='wallpaper.nxv')
    parser.add_argument('--fps', type=int, default=24, choices=range(1, 61), metavar='1-60')
    parser.add_argument('--seconds', type=float, help='only convert this much from the start')
    parser.add_argument('--bitrate', default='6M', help='.ivf only (default 6M)')
    args = parser.parse_args()

    video = (f'fps={args.fps},'
             f'scale={WIDTH}:{HEIGHT}:force_original_aspect_ratio=increase:flags=lanczos'
             ':out_color_matrix=bt709:out_range=tv,'
             f'crop={WIDTH}:{HEIGHT}')
    limit = ['-t', str(args.seconds)] if args.seconds else []
    if args.output.lower().endswith('.ivf'):
        encode_av1(args, limit, video)
        return

    ffmpeg = subprocess.Popen(
        ['ffmpeg', '-v', 'error', '-i', args.input, *limit, '-an', '-vf', video,
         '-pix_fmt', 'nv12', '-f', 'rawvideo', '-'],
        stdout=subprocess.PIPE)

    frames = 0
    partial = args.output + '.part'
    with open(partial, 'wb') as out:
        out.write(header(args.fps, 0))
        while True:
            frame = ffmpeg.stdout.read(NV12_SIZE)
            if len(frame) < NV12_SIZE:
                break
            out.write(frame.ljust(STRIDE, b'\0'))
            frames += 1
        out.seek(0)
        out.write(header(args.fps, frames))

    if ffmpeg.wait() or not frames:
        os.remove(partial)
        sys.exit('ffmpeg failed')
    os.replace(partial, args.output)

    size = os.path.getsize(args.output)
    fits = 'fits in memory' if frames * STRIDE <= RAM_SIZE else 'will stream while playing'
    print(f'{args.output}: {frames} frames, {frames / args.fps:.1f} s, {size / 2**20:.0f} MiB, {fits}')


if __name__ == '__main__':
    main()
