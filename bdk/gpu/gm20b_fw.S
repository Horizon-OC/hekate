/* gm20b firmware. gm20b/ is assembled from bdk/ucode/gm20b, gpu/firmware/ is from linux-firmware */

.macro blob name, path
	.section .rodata.gm20b_fw_\name, "a"
	.balign 4
	.global gm20b_fw_\name
	.global gm20b_fw_\name\()_end
gm20b_fw_\name:
	.incbin "\path"
gm20b_fw_\name\()_end:
.endm

blob acr_bl,     "gm20b/acr_bl.bin"
blob acr_ucode,  "gpu/firmware/gm20b/acr/ucode_load.bin"
blob fecs_bl,    "gm20b/fecs_bl.bin"
blob fecs_inst,  "gm20b/fecs_inst.bin"
blob fecs_data,  "gpu/firmware/gm20b/gr/fecs_data.bin"
blob fecs_sig,   "gpu/firmware/gm20b/gr/fecs_sig.bin"
blob gpccs_inst, "gm20b/gpccs_inst.bin"
blob gpccs_data, "gpu/firmware/gm20b/gr/gpccs_data.bin"
blob sw_nonctx,  "gpu/firmware/gm20b/gr/sw_nonctx.bin"
blob sw_ctx,     "gpu/firmware/gm20b/gr/sw_ctx.bin"
blob sw_bundle,  "gpu/firmware/gm20b/gr/sw_bundle_init.bin"
blob sw_method,  "gpu/firmware/gm20b/gr/sw_method_init.bin"
