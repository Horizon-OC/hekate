deko3d 0.5.0 (commit 373bfd43), https://github.com/devkitPro/deko3d, zlib license.

This is an altered version, which runs bare metal on the gm20b driver in bdk/gpu
instead of on Horizon. Changes from upstream:

- libnx's nv* calls are replaced with gm20b_* calls. dk_platform.h has the rest
  of what was needed from libnx.
- Fences are semaphores only. There are no syncpoints, and no swapchain.
- Memory blocks come from the driver's heap, and are uncached.
- Images are never compressed, and Zcull is off.
- Register writes that upstream does through Nintendo's FECS firmware are part
  of the golden context instead (_ctx_deko3d() in gm20b_gr.c). Changing the
  conservative rasterization dilation at runtime is not supported.
- SetShaderExceptions is a software method, and is set in the golden context too.
- The shader local and shared memory windows are moved out of the heap's VA range.

Usage: gm20b_init() and gm20b_gr_init() before dkDeviceCreate(). The application
defines dk_bdk_fatal(int result), which is called on errors and must not return.
Present by copying to a pitch linear memory block and giving it to VIC.
