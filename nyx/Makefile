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
		gui_tools_files gui_bgm gui_wallpaper gui_l4t_oc gui_modchip gui_frost fe_emummc_tools fe_emmc_tools

CPU0_NAMES += actmon audio hda clock di vic nvdec i2c timer gpio pinmux pmc se smmu tsec uart fuse kfuse \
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

CPU0_NAMES += cpu0_start cpu0_main cpu0_libc cpu0_stubs cpu0_dfll cpu1_decoder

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
		$(BDKINC) -I../bdk/libs -I../bdk/libs/lvgl -Iccplex -I$(DAV1D_DIR)/include
CPU0_LDFLAGS = $(CPU0_ARCH) -nostdlib -T ccplex/cpu0.ld -Wl,--gc-sections

TRACK_CPU0 = $(CPU0_BUILDDIR)/.cflags

DAV1D_DIR      := ../thirdparty/dav1d
DAV1D_BUILDDIR := $(CPU0_BUILDDIR)/dav1d
DAV1D_C    := cdf cpu ctx data decode dequant_tables getbits intra_edge itx_1d lf_mask lib log mem \
		msac obu pal picture qm ref refmvs scan tables thread_task warpmv wedge arm/cpu
DAV1D_TMPL := cdef_apply_tmpl cdef_tmpl fg_apply_tmpl filmgrain_tmpl ipred_prepare_tmpl ipred_tmpl \
		itx_tmpl lf_apply_tmpl loopfilter_tmpl looprestoration_tmpl lr_apply_tmpl mc_tmpl recon_tmpl
DAV1D_ASM  := itx looprestoration_common msac refmvs cdef filmgrain ipred loopfilter looprestoration mc
DAV1D_OBJS := $(addprefix $(DAV1D_BUILDDIR)/, $(addsuffix .c.o, $(DAV1D_C) $(DAV1D_TMPL)) \
		$(addprefix arm/64/, $(addsuffix .S.o, $(DAV1D_ASM))))

# Allocations are renamed to CPU1's own pool: the Nyx heap is not thread safe.
DAV1D_CFLAGS = $(CPU0_ARCH) -O3 -std=gnu11 -DNDEBUG -fomit-frame-pointer -fno-stack-protector -fno-pic \
		-fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -w \
		-Dmalloc=nyxdec_malloc -Dfree=nyxdec_free -Drealloc=nyxdec_realloc \
		-Dcalloc=nyxdec_calloc -Dmemalign=nyxdec_memalign \
		-I$(DAV1D_DIR)/baremetal -I$(DAV1D_DIR) -I$(DAV1D_DIR)/include -I$(DAV1D_DIR)/src

$(addprefix $(DAV1D_BUILDDIR)/, $(addsuffix .c.o, $(DAV1D_TMPL))): DAV1D_EXTRA := -DBITDEPTH=8

$(DAV1D_BUILDDIR)/%.c.o: $(DAV1D_DIR)/src/%.c $(TRACK_CPU0)
	@mkdir -p $(dir $@)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(DAV1D_CFLAGS) $(DAV1D_EXTRA) -MMD -MP -c $< -o $@

$(DAV1D_BUILDDIR)/%.S.o: $(DAV1D_DIR)/src/%.S $(TRACK_CPU0)
	@mkdir -p $(dir $@)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(DAV1D_CFLAGS) -MMD -MP -c $< -o $@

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

$(CPU0_BUILDDIR)/%.o: %.c $(TRACK_CPU0) | $(CPU0_BUILDDIR)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(CPU0_CFLAGS) $(CPU0_EXTRA) -MMD -MP -c $< -o $@

$(CPU0_BUILDDIR)/%.o: %.S $(TRACK_CPU0) | $(CPU0_BUILDDIR)
	@$(NYXECHO) Building $@
	@$(CPU0_CC) $(CPU0_CFLAGS) -MMD -MP -c $< -o $@

# Nyx has its own strtol and strtoul. The linker takes the first definition.
$(CPU0_BUILDDIR)/cpu0.elf: $(CPU0_OBJS) $(DAV1D_OBJS) $(FFMPEG_BUILDDIR)/libffmpeg.a
	@$(CPU0_CC) $(CPU0_LDFLAGS) $(CPU0_OBJS) $(DAV1D_OBJS) -Wl,--allow-multiple-definition -Wl,--start-group $(FFMPEG_BUILDDIR)/libffmpeg.a \
		-lc -lm -lgcc -Wl,--end-group -o $@

$(CPU0_BUILDDIR)/cpu0.bin: $(CPU0_BUILDDIR)/cpu0.elf
	@$(CPU0_OBJCOPY) -S -O binary $< $@
	@echo "CPU0 image: $$(wc -c < $@) Bytes"

$(BUILDDIR)/cpu0_blob.o: $(CPU0_BUILDDIR)/cpu0.bin

-include $(CPU0_OBJS:.o=.d) $(DAV1D_OBJS:.o=.d)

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
