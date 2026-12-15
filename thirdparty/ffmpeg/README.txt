https://github.com/averne/FFmpeg, branch envideo, commit 8a49f6e67e (8.1.1). LGPL-2.1-or-later.

Only the files that the configuration below compiles or includes are kept.
Sources are unmodified. config/ holds what configure generated.

  Video:      mjpeg mpeg1video mpeg2video mpeg4 vc1 wmv3 h264 hevc vp8 vp9,
              each with its envideo hwaccel
  Audio:      aac mp3 mp2 ac3 eac3 opus vorbis flac wmav1 wmav2 wmapro
              pcm (s16le s16be s24le f32le u8)
  Containers: mov matroska avi asf mpegts mpegps ivf
  Libraries:  avutil avcodec avformat swresample

Configure options: --disable-everything --disable-autodetect --enable-small
--disable-asm --disable-pthreads --disable-network --disable-avfilter
--disable-swscale --disable-avdevice --enable-envideo, for bare metal aarch64.
