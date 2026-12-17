ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

include $(DEVKITARM)/base_rules

################################################################################

NYX_LOAD_ADDR := 0x81000000
NYX_MAGIC := 0x43544347 #"GCTC"
include ./../Versions.inc

################################################################################

TARGET := nyx
BUILDDIR := ./../build/$(TARGET)
OUTPUTDIR := ./../output
SOURCEDIR = nyx_gui
BDKDIR := bdk
BDKINC := -I../$(BDKDIR)
VPATH = $(dir $(wildcard ./$(SOURCEDIR)/)) $(dir $(wildcard ./$(SOURCEDIR)/*/)) $(dir $(wildcard ./$(SOURCEDIR)/*/*/))
VPATH += ccplex/
VPATH += $(dir $(wildcard ./$(SOURCEDIR)/*/*/*/)) $(dir $(wildcard ./$(SOURCEDIR)/*/*/*/*/))
VPATH += $(dir $(wildcard ../$(BDKDIR)/)) $(dir $(wildcard ../$(BDKDIR)/*/)) $(dir $(wildcard ../$(BDKDIR)/*/*/)) $(dir $(wildcard ../$(BDKDIR)/*/*/*/))

# Track compiler flags
TRACK_CFLAGS = $(BUILDDIR)/.cflags
TRACK_LDFLAGS = $(BUILDDIR)/.ldflags

# Nyx runs on CPU0. BPMP only boots, trains DRAM and hosts it.

# BPMP objects.
OBJS =  start exception_handlers nyx heap gfx config cpu0_host cpu0_blob bt_boot
OBJS += bpmp ccplex clock di i2c irq timer gpio pinmux pmc uart fuse \
		mc minerva mariko_mtc mariko_mtc_oc mtc_uncompress sdmmc sdmmc_driver emmc sd max7762x max77620-rtc hw_init \
		btn ini util dirlist ianos elfload elfreloc_arm diskio ff ffunicode ffsystem

# CPU0 objects: all of Nyx.
CPU0_NAMES =  nyx heap gfx config \
		gui gui_info gui_tools gui_options gui_emmc_tools gui_emummc_tools gui_tools_partition_manager \
		gui_tools_files gui_bgm gui_wallpaper gui_l4t_oc gui_modchip gui_frost gui_gpu_ui fe_emummc_tools fe_emmc_tools

CPU0_NAMES += actmon audio hda clock di vic gm20b gm20b_ce gm20b_gr gm20b_fw nvdec i2c timer gpio pinmux pmc se smmu tsec uart fuse kfuse \
		mc sdram ramdisk sdmmc sdmmc_driver emmc sd nx_emmc_bis \
		dpout usbpd bm92t36 bq24193 max17050 max7762x max77620-rtc regulator_5v \
		touch joycon tmp451 fan \
		usbd xusbd usb_descriptors usb_gadget_ums usb_gadget_hid \
		hw_init mtc_uncompress

CPU0_NAMES += btn dirlist ini util sprintf hos pkg1 pkg2

CPU0_NAMES += diskio ff ffunicode ffsystem blz bt bt_keys gui_bt_pair \
		lv_group lv_indev lv_obj lv_refr lv_style lv_vdb \
		lv_draw lv_draw_rbasic lv_draw_vbasic lv_draw_arc lv_draw_img \
		lv_draw_label lv_draw_line lv_draw_rect lv_draw_triangle \
		lv_hal_disp lv_hal_indev lv_hal_tick \
		interui_20 interui_30 ubuntu_mono hekate_symbol_20 hekate_symbol_30 hekate_symbol_120 lv_font_builtin \
		lv_anim lv_area lv_circ lv_color lv_font lv_ll lv_math lv_mem lv_task lv_txt lv_gc \
		lv_bar lv_btn lv_btnm lv_cb lv_cont lv_ddlist lv_img lv_kb lv_label lv_line lv_list lv_lmeter lv_mbox \
		lv_page lv_roller lv_slider lv_sw lv_tabview lv_ta lv_win lv_log lv_imgbtn \
		lv_theme lv_theme_hekate

# CPU0's own parts (ccplex/).
CPU0_NAMES += envideo_bm video_mem video_os video_player

CPU0_NAMES += gui_download wifi wifi_co wifi_drv net wpa wlanfw wlanfw_parse lz4 inet https ftp ftp_socket_lwip ftp_vfs_fatfs ftpsrv unzip

CPU0_NAMES += cpu0_start cpu0_main cpu0_libc cpu0_stubs cpu0_dfll

OBJS := $(addsuffix .o, $(OBJS))
OBJS := $(addprefix $(BUILDDIR)/, $(OBJS))

GFX_INC   := '"../nyx/$(SOURCEDIR)/gfx/gfx.h"'
FFCFG_INC := '"../nyx/$(SOURCEDIR)/libs/fatfs/ffconf.h"'

################################################################################

CUSTOMDEFINES := -DNYX_LOAD_ADDR=$(NYX_LOAD_ADDR) -DNYX_MAGIC=$(NYX_MAGIC)
CUSTOMDEFINES += -DNYX_VER_MJ=$(NYXVERSION_MAJOR) -DNYX_VER_MN=$(NYXVERSION_MINOR) -DNYX_VER_HF=$(NYXVERSION_HOTFX) -DNYX_VER_RL=$(NYXVERSION_REL)

# BDK defines.
CUSTOMDEFINES += -DBDK_MINERVA_CFG_FROM_RAM -DBDK_SDMMC_EXTRA_PRINT -DBDK_SDMMC_UHS_DDR200_SUPPORT
CUSTOMDEFINES += -DGFX_INC=$(GFX_INC) -DFFCFG_INC=$(FFCFG_INC)

#CUSTOMDEFINES += -DDEBUG

# UART Logging: Max baudrate 12.5M. Disables Joycon on Nyx if UARTB or UARTC.
# DEBUG_UART_PORT - 0: UART_A, 1: UART_B, 2: UART_C.
#CUSTOMDEFINES += -DDEBUG_UART_BAUDRATE=1000000 -DDEBUG_UART_INVERT=0 -DDEBUG_UART_PORT=1

# LvGL UART LOG.
#CUSTOMDEFINES += -DDEBUG_UART_LV_LOG

#TODO: Considering reinstating some of these when pointer warnings have been fixed.
WARNINGS := -Wall -Wsign-compare -Wtype-limits -Wno-array-bounds -Wno-stringop-overread -Wno-stringop-overflow
#-fno-delete-null-pointer-checks
#-Wstack-usage=byte-size -fstack-usage

ARCH := -march=armv4t -mtune=arm7tdmi -mthumb-interwork $(WARNINGS)
CFLAGS = $(ARCH) -O2 -g -gdwarf-4 -nostdlib -ffunction-sections -fdata-sections -fomit-frame-pointer -std=gnu11 $(CUSTOMDEFINES)
LDFLAGS = $(ARCH) -nostartfiles -lgcc -Wl,--nmagic,--gc-sections -Xlinker --defsym=NYX_LOAD_ADDR=$(NYX_LOAD_ADDR)

ifndef NYXECHO
T := $(shell $(MAKE) $(BUILDDIR)/$(TARGET).elf --no-print-directory -nrRf $(firstword $(MAKEFILE_LIST)) NYXECHO="NYXOBJ" | grep -c "NYXOBJ")

N := x
C = $(words $N)$(eval N := x $N)
NYXECHO = echo -ne "\r`expr "  [\`expr $C '*' 100 / $T\`" : '.*\(....\)$$'`%]\033[K"
endif

################################################################################

.DEFAULT_GOAL := all

CPU0_BUILDDIR := ./../build/nyx_cpu0
CPU0_OBJS := $(addprefix $(CPU0_BUILDDIR)/, $(addsuffix .o, $(CPU0_NAMES)))

# CPU0 and the decoder cores run AArch64.
DEVKITA64 ?= $(DEVKITPRO)/devkitA64
CPU0_CC      := $(DEVKITA64)/bin/aarch64-none-elf-gcc
CPU0_OBJCOPY := $(DEVKITA64)/bin/aarch64-none-elf-objcopy

# -mno-outline-atomics: the libgcc helpers expect an OS.
CPU0_ARCH := -march=armv8-a -mtune=cortex-a57 -mno-outline-atomics
# The pointer cast warnings are off since every address Nyx uses is below 4GB.
CPU0_CFLAGS = $(CPU0_ARCH) -Ofast -ffreestanding -fno-builtin -fno-stack-protector -fno-pic \
		-fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -std=gnu11 \
		-Wall -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable \
		-Wno-pointer-to-int-cast -Wno-int-to-pointer-cast \
		$(CUSTOMDEFINES) -DNYX_CPU0_IMAGE -DBDK_HW_EXTRA_DEINIT \
		$(BDKINC) -I../bdk/libs -I../bdk/libs/lvgl -Iccplex \
		-I$(SOURCEDIR)/inet/port -I$(LWIP_DIR)/src/include -I$(MBEDTLS_DIR)/include \
		'-DMBEDTLS_CONFIG_FILE=<mbedtls_config.h>' -I$(MINIZ_DIR) $(MINIZ_DEFS) $(FTPSRV_DEFS)
FTPSRV_DIR  := ../thirdparty/ftpsrv
FTPSRV_DEFS := -I$(FTPSRV_DIR) -I$(SOURCEDIR)/inet '-DFTP_SOCKET_HEADER="ftp_socket_lwip.h"' '-DFTP_VFS_HEADER="ftp_vfs_fatfs.h"' \
		'-DFTPSRV_VERSION_STR="nyx"' -DHAVE_STRNCASECMP=1 -DFTP_MAX_SESSIONS=4 -DFTP_PATHNAME_SIZE=768 -DFTP_FILE_BUFFER_SIZE=16384
vpath ftpsrv.c $(FTPSRV_DIR)
MINIZ_DIR   := ../thirdparty/miniz
MINIZ_DEFS  := -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ARCHIVE_WRITING_APIS -DMINIZ_NO_ZLIB_COMPATIBLE_NAMES -DMINIZ_NO_MALLOC
CPU0_LDFLAGS = $(CPU0_ARCH) -nostdlib -T ccplex/cpu0.ld -Wl,--gc-sections

TRACK_CPU0 = $(CPU0_BUILDDIR)/.cflags

# lwIP and mbedTLS, for HTTPS over Wi-Fi.
LWIP_DIR    := ../thirdparty/lwip
MBEDTLS_DIR := ../thirdparty/mbedtls
NET_LIB_OBJS := $(patsubst $(LWIP_DIR)/src/%.c, $(CPU0_BUILDDIR)/lwip/%.o, \
		$(wildcard $(LWIP_DIR)/src/core/*.c $(LWIP_DIR)/src/core/ipv4/*.c) $(LWIP_DIR)/src/netif/ethernet.c) \
		$(CPU0_BUILDDIR)/miniz/miniz.o \
		$(patsubst $(MBEDTLS_DIR)/library/%.c, $(CPU0_BUILDDIR)/mbedtls/%.o, $(wildcard $(MBEDTLS_DIR)/library/*.c))

NET_LIB_CFLAGS = $(CPU0_ARCH) -O2 -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-strict-aliasing \
		-fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -std=gnu11 -w \
		-I$(SOURCEDIR)/inet/port '-DMBEDTLS_CONFIG_FILE=<mbedtls_config.h>'

$(CPU0_BUILDDIR)/lwip/%.o: $(LWIP_DIR)/src/%.c $(TRACK_CPU0)
	@mkdir -p $(dir $@)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(NET_LIB_CFLAGS) -I$(LWIP_DIR)/src/include -MMD -MP -c $< -o $@

$(CPU0_BUILDDIR)/mbedtls/%.o: $(MBEDTLS_DIR)/library/%.c $(TRACK_CPU0)
	@mkdir -p $(dir $@)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(NET_LIB_CFLAGS) -I$(MBEDTLS_DIR)/include -I$(MBEDTLS_DIR)/library -MMD -MP -c $< -o $@

$(CPU0_BUILDDIR)/miniz/miniz.o: $(MINIZ_DIR)/miniz.c $(TRACK_CPU0)
	@mkdir -p $(dir $@)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(NET_LIB_CFLAGS) $(MINIZ_DEFS) -MMD -MP -c $< -o $@

# bdk's bool has to come before stdbool.h's.
$(CPU0_BUILDDIR)/ftpsrv.o: CPU0_CFLAGS += -include utils/types.h

# FFmpeg with the envideo (NVDEC) hwaccel. See thirdparty/ffmpeg/README.txt.
# These use it, so they need its headers and a hosted libc.
FFMPEG_USERS := $(addprefix $(CPU0_BUILDDIR)/, envideo_bm.o video_mem.o video_os.o video_player.o)
$(FFMPEG_USERS): CPU0_EXTRA = -fhosted -I../thirdparty/ffmpeg/config -I../thirdparty/ffmpeg -I../thirdparty/envideo/include
FFMPEG_DIR      := ../thirdparty/ffmpeg
FFMPEG_BUILDDIR := $(CPU0_BUILDDIR)/ffmpeg
include $(FFMPEG_DIR)/objs.mk
FFMPEG_OBJS := $(addprefix $(FFMPEG_BUILDDIR)/, $(FFMPEG_NAMES))
FFMPEG_CFLAGS = $(CPU0_ARCH) -Os -std=c17 -U__STRICT_ANSI__ -fno-pic -fomit-frame-pointer -fno-math-errno \
		-fno-signed-zeros -ffunction-sections -fdata-sections -w -Werror=implicit-function-declaration \
		-DHAVE_AV_CONFIG_H -D_GNU_SOURCE -D_ISOC11_SOURCE -D_FILE_OFFSET_BITS=64 -D_LARGEFILE_SOURCE \
		-D_XOPEN_SOURCE=600 -I$(FFMPEG_DIR)/config -I$(FFMPEG_DIR) -I$(FFMPEG_DIR)/compat/stdbit \
		-I../thirdparty/envideo/include -Dmalloc=nyxff_malloc -Dfree=nyxff_free -Drealloc=nyxff_realloc \
		-Dcalloc=nyxff_calloc -Dmemalign=nyxff_memalign

# Rebuild when the FFmpeg flags change too.
TRACK_FFMPEG := $(FFMPEG_BUILDDIR)/.cflags

$(TRACK_FFMPEG): FORCE
	@mkdir -p $(dir $@)
	@echo '$(FFMPEG_CFLAGS)' | cmp -s - $@ || echo '$(FFMPEG_CFLAGS)' > $@

FORCE:

$(FFMPEG_BUILDDIR)/%.o: $(FFMPEG_DIR)/%.c $(TRACK_CPU0) $(TRACK_FFMPEG)
	@mkdir -p $(dir $@)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(FFMPEG_CFLAGS) -DBUILDING_$(firstword $(subst /, ,$*)) -iquote $(FFMPEG_DIR)/$(firstword $(subst /, ,$*)) -MMD -MP -c $< -o $@

$(FFMPEG_BUILDDIR)/libffmpeg.a: $(FFMPEG_OBJS)
	@rm -f $@
	@$(DEVKITA64)/bin/aarch64-none-elf-ar rcs $@ $(FFMPEG_OBJS)

ffmpeg: $(FFMPEG_BUILDDIR)/libffmpeg.a

-include $(FFMPEG_OBJS:.o=.d)

$(CPU0_BUILDDIR):
	@mkdir -p "$(CPU0_BUILDDIR)"

$(TRACK_CPU0): | $(CPU0_BUILDDIR)
	@echo '$(CPU0_CFLAGS)' | cmp -s - $@ || echo '$(CPU0_CFLAGS)' > $@

# Runs before the MMU is on, where unaligned accesses fault.
$(CPU0_BUILDDIR)/cpu0_main.o: CPU0_EXTRA := -mstrict-align

# The Wi-Fi driver reads device memory and unaligned firmware messages.
$(addprefix $(CPU0_BUILDDIR)/, wifi_drv.o net.o wpa.o): CPU0_EXTRA := -O2 -mstrict-align -mgeneral-regs-only \
		-fno-tree-loop-distribute-patterns -fno-strict-aliasing

$(CPU0_BUILDDIR)/%.o: %.c $(TRACK_CPU0) | $(CPU0_BUILDDIR)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(CPU0_CFLAGS) $(CPU0_EXTRA) -MMD -MP -c $< -o $@

$(CPU0_BUILDDIR)/%.o: %.S $(TRACK_CPU0) | $(CPU0_BUILDDIR)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(CPU0_CFLAGS) $(CPU0_EXTRA) -MMD -MP -c $< -o $@

# VIC FCE microcode
# Windows path. Run through cmd, as it has its own msys-2.0.dll and won't load under devkitPro's.
ENVYAS ?= C:\customCommands\envyas.exe
UCODE_DIR := $(CPU0_BUILDDIR)/ucode

$(UCODE_DIR)/vic_fce_ucode.inc: ../bdk/ucode/vcomp.asm
	@mkdir -p $(dir $@)
	@echo "Assembling $<"
	@cmd //c "$(ENVYAS) -m vcomp -i -o $(UCODE_DIR)/fce.bin $<"
	@test -s $(UCODE_DIR)/fce.bin
	@truncate -s %4 $(UCODE_DIR)/fce.bin
	@od -An -v -tx1 $(UCODE_DIR)/fce.bin | sed -E 's/([0-9a-f]{2})/0x\1,/g' > $@

$(CPU0_BUILDDIR)/vic.o: $(UCODE_DIR)/vic_fce_ucode.inc
$(CPU0_BUILDDIR)/vic.o: CPU0_EXTRA = -I$(UCODE_DIR)

# GPU shaders, compiled to DKSH with devkitPro's uam.
UAM ?= $(DEVKITPRO)/tools/bin/uam
SHADER_DIR := $(SOURCEDIR)/frontend/shaders
SHADER_BUILDDIR := $(CPU0_BUILDDIR)/shaders

$(SHADER_BUILDDIR)/%_vsh.inc: $(SHADER_DIR)/%_vsh.glsl
	@mkdir -p $(dir $@)
	@$(UAM) -s vert -o $(@:.inc=.dksh) $<
	@od -An -v -tx1 $(@:.inc=.dksh) | sed -E 's/([0-9a-f]{2})/0x\1,/g' > $@

$(SHADER_BUILDDIR)/%_fsh.inc: $(SHADER_DIR)/%_fsh.glsl
	@mkdir -p $(dir $@)
	@$(UAM) -s frag -o $(@:.inc=.dksh) $<
	@od -An -v -tx1 $(@:.inc=.dksh) | sed -E 's/([0-9a-f]{2})/0x\1,/g' > $@

$(SHADER_BUILDDIR)/%_csh.inc: $(SHADER_DIR)/%_csh.glsl
	@mkdir -p $(dir $@)
	@$(UAM) -s comp -o $(@:.inc=.dksh) $<
	@od -An -v -tx1 $(@:.inc=.dksh) | sed -E 's/([0-9a-f]{2})/0x\1,/g' > $@

$(CPU0_BUILDDIR)/gui_gpu_ui.o: $(addprefix $(SHADER_BUILDDIR)/, ui_vsh.inc ui_fsh.inc ui_resolve_fsh.inc frost_vsh.inc frost_fsh.inc)
$(CPU0_BUILDDIR)/gui_gpu_ui.o: CPU0_EXTRA = -I$(SHADER_BUILDDIR) -I$(DEKO3D_DIR)/include

# deko3d, on the gm20b driver. Its engine headers and MME macros are generated
# with devkitPro's dekotools.
CPU0_CXX := $(DEVKITA64)/bin/aarch64-none-elf-g++
DEKODEF ?= $(DEVKITPRO)/tools/bin/dekodef
DEKOMME ?= $(DEVKITPRO)/tools/bin/dekomme
DEKO3D_DIR := ../bdk/gpu/deko3d
DEKO3D_BUILDDIR := $(CPU0_BUILDDIR)/deko3d
DEKO3D_GENDIR := $(DEKO3D_BUILDDIR)/gen

DEKO3D_SRCS := $(wildcard $(DEKO3D_DIR)/*.cpp $(DEKO3D_DIR)/maxwell/*.cpp)
DEKO3D_OBJS := $(patsubst $(DEKO3D_DIR)/%.cpp, $(DEKO3D_BUILDDIR)/%.o, $(DEKO3D_SRCS))
DEKO3D_HDRS := $(addprefix $(DEKO3D_GENDIR)/, engine_2d.h engine_3d.h engine_compute.h engine_copy.h engine_gpfifo.h engine_inline.h mme_macros.h)
DEKO3D_MMES := $(DEKO3D_GENDIR)/engine_3d.mme $(sort $(wildcard $(DEKO3D_DIR)/maxwell/*.mme))

DEKO3D_CXXFLAGS = $(CPU0_ARCH) -O2 -std=gnu++17 -DNDEBUG=1 -D__DK_INTERNAL__ -DNYX_CPU0_IMAGE \
		-fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-stack-protector -fno-pic \
		-fno-asynchronous-unwind-tables -fno-strict-aliasing -ffunction-sections -fdata-sections \
		-Wall -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable \
		$(BDKINC) -I$(DEKO3D_DIR) -I$(DEKO3D_DIR)/maxwell -I$(DEKO3D_DIR)/include -I$(DEKO3D_GENDIR)

$(DEKO3D_GENDIR)/engine_3d.h $(DEKO3D_GENDIR)/engine_3d.mme &: $(DEKO3D_DIR)/maxwell/engine_3d.def
	@mkdir -p $(dir $@)
	@$(DEKODEF) -h $(DEKO3D_GENDIR)/engine_3d.h -m $(DEKO3D_GENDIR)/engine_3d.mme $<

$(DEKO3D_GENDIR)/%.h: $(DEKO3D_DIR)/maxwell/%.def
	@mkdir -p $(dir $@)
	@$(DEKODEF) -h $@ $<

$(DEKO3D_GENDIR)/mme_macros.h: $(DEKO3D_MMES)
	@mkdir -p $(dir $@)
	@$(DEKOMME) -o $@ $^

$(DEKO3D_BUILDDIR)/%.o: $(DEKO3D_DIR)/%.cpp $(DEKO3D_HDRS) $(TRACK_CPU0)
	@mkdir -p $(dir $@)
	@$(NYXECHO) Building $@
	@$(CPU0_CXX) $(DEKO3D_CXXFLAGS) -MMD -MP -c $< -o $@

-include $(DEKO3D_OBJS:.o=.d)

# gm20b falcon microcode. FECS is signature checked, so these must assemble byte-identical.
GM20B_UCODE := $(addprefix $(UCODE_DIR)/gm20b/, acr_bl.bin fecs_bl.bin fecs_inst.bin gpccs_inst.bin)

$(UCODE_DIR)/gm20b/%.bin: ../bdk/ucode/gm20b/%.asm
	@mkdir -p $(dir $@)
	@echo "Assembling $<"
	@rm -f $@
	@cmd //c "$(ENVYAS) -m falcon -V fuc5 -i -o $@ $<"
	@test -s $@

# -MMD doesn't see .incbin.
$(CPU0_BUILDDIR)/gm20b_fw.o: $(GM20B_UCODE) $(wildcard ../bdk/gpu/firmware/gm20b/*/*.bin)
$(CPU0_BUILDDIR)/gm20b_fw.o: CPU0_EXTRA = -I$(UCODE_DIR)

# Nyx has its own strtol and strtoul. The linker takes the first definition.
$(CPU0_BUILDDIR)/cpu0.elf: $(CPU0_OBJS) $(DEKO3D_OBJS) $(NET_LIB_OBJS) $(FFMPEG_BUILDDIR)/libffmpeg.a
	@$(CPU0_CC) $(CPU0_LDFLAGS) $(CPU0_OBJS) $(DEKO3D_OBJS) $(NET_LIB_OBJS) -Wl,--allow-multiple-definition -Wl,--start-group $(FFMPEG_BUILDDIR)/libffmpeg.a \
		-lc -lm -lgcc -Wl,--end-group -o $@

$(CPU0_BUILDDIR)/cpu0.bin: $(CPU0_BUILDDIR)/cpu0.elf
	@$(CPU0_OBJCOPY) -S -O binary $< $@
	@echo "CPU0 image: $$(wc -c < $@) Bytes"

$(BUILDDIR)/cpu0_blob.o: $(CPU0_BUILDDIR)/cpu0.bin

-include $(CPU0_OBJS:.o=.d) $(NET_LIB_OBJS:.o=.d)

.PHONY: all clean ffmpeg

all: $(TARGET).bin
	@echo "--------------------------------------"
	@echo -n "Nyx size: "
	$(eval BIN_SIZE = $(shell wc -c < $(OUTPUTDIR)/$(TARGET).bin))
	@echo $(BIN_SIZE)" Bytes"
	@echo "--------------------------------------"

clean:
	@rm -rf $(OBJS)
	@rm -rf $(BUILDDIR)
	@rm -rf $(CPU0_BUILDDIR)
	@rm -rf $(OUTPUTDIR)

$(TARGET).bin: $(BUILDDIR)/$(TARGET).elf
	@$(OBJCOPY) -S -O binary $< $(OUTPUTDIR)/$@

$(BUILDDIR)/$(TARGET).elf: $(OBJS) $(TRACK_LDFLAGS)
	@echo -ne "\r[100%] Linking $(TARGET).elf\033[K"
	@$(CC) $(LDFLAGS) -T $(SOURCEDIR)/link.ld $(OBJS) -o $@
	@printf "\n$(TARGET) was built with the following flags:\nCFLAGS:  $(CFLAGS)\nLDFLAGS: $(LDFLAGS)\n"

$(BUILDDIR)/%.o: %.c $(TRACK_CFLAGS) | $(BUILDDIR)
	@$(NYXECHO) Building $@
	@$(CC) $(CFLAGS) $(BDKINC) -MMD -MP -c $< -o $@

$(BUILDDIR)/%.o: %.S $(TRACK_CFLAGS) | $(BUILDDIR)
	@$(NYXECHO) Building $@
	@$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILDDIR):
	@mkdir -p "$(BUILDDIR)"
	@mkdir -p "$(OUTPUTDIR)"

# Non objects change detectors.
$(TRACK_CFLAGS): $(BUILDDIR)
	@echo '$(CFLAGS)' | cmp -s - $@ || echo '$(CFLAGS)' > $@
$(TRACK_LDFLAGS): $(BUILDDIR)
	@echo '$(LDFLAGS)' | cmp -s - $@ || echo '$(LDFLAGS)' > $@
-include $(OBJS:.o=.d)
