#!/usr/bin/env python3
"""Makes a wallpaper NVDEC can play: 1280x720 H.264, no audio.

Copy the result to bootloader/res/ as wallpaper.mp4.
"""
import argparse
import os
import subprocess
import sys

WIDTH, HEIGHT = 1280, 720


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('input')
    parser.add_argument('output', nargs='?', default='wallpaper.mp4')
    parser.add_argument('--fps', type=int, default=30, choices=range(1, 61), metavar='1-60')
    parser.add_argument('--seconds', type=float, help='only convert this much from the start')
    parser.add_argument('--bitrate', default='8M', help='default 8M')
    args = parser.parse_args()

    video = (f'fps={args.fps},'
             f'scale={WIDTH}:{HEIGHT}:force_original_aspect_ratio=increase:flags=lanczos'
             ':out_color_matrix=bt709:out_range=tv,'
             f'crop={WIDTH}:{HEIGHT}')
    limit = ['-t', str(args.seconds)] if args.seconds else []
    partial = args.output + '.part'

    result = subprocess.run(
        ['ffmpeg', '-v', 'error', '-y', '-i', args.input, *limit, '-an', '-vf', video,
         '-pix_fmt', 'yuv420p', '-c:v', 'libx264', '-profile:v', 'high', '-level', '4.1',
         '-b:v', args.bitrate, '-maxrate', args.bitrate, '-bufsize', args.bitrate,
         '-g', str(args.fps * 2), '-bf', '2', '-colorspace', 'bt709', '-color_primaries', 'bt709',
         '-color_trc', 'bt709', '-color_range', 'tv', '-movflags', '+faststart', '-f', 'mp4', partial])
    if result.returncode:
        if os.path.exists(partial):
            os.remove(partial)
        sys.exit('ffmpeg failed')

    os.replace(partial, args.output)
    print(f'{args.output}: {os.path.getsize(args.output) / 2**20:.1f} MiB')


if __name__ == '__main__':
    main()
