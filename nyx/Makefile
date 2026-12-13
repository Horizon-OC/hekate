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
OBJS =  start exception_handlers nyx heap gfx config cpu0_host cpu0_blob
OBJS += bpmp ccplex clock di i2c irq timer gpio pinmux pmc uart fuse \
		mc minerva mariko_mtc mtc_uncompress sdmmc sdmmc_driver emmc sd max7762x max77620-rtc hw_init \
		btn ini util dirlist ianos elfload elfreloc_arm diskio ff ffunicode ffsystem

# CPU0 objects: all of Nyx.
CPU0_NAMES =  nyx heap gfx config \
		gui gui_info gui_tools gui_options gui_emmc_tools gui_emummc_tools gui_tools_partition_manager \
		gui_tools_files gui_bgm gui_wallpaper gui_l4t_oc fe_emummc_tools fe_emmc_tools

CPU0_NAMES += actmon audio clock di vic i2c timer gpio pinmux pmc se smmu tsec uart fuse kfuse \
		mc sdram ramdisk sdmmc sdmmc_driver emmc sd nx_emmc_bis \
		dpout usbpd bm92t36 bq24193 max17050 max7762x max77620-rtc regulator_5v \
		touch joycon tmp451 fan \
		usbd xusbd usb_descriptors usb_gadget_ums usb_gadget_hid \
		hw_init mtc_uncompress

CPU0_NAMES += btn dirlist ianos ini util sprintf hos pkg1 pkg2

CPU0_NAMES += diskio ff ffunicode ffsystem elfload elfreloc_arm blz bt gui_bt_pair \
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

CPU0_ARCH := -march=armv7-a -mtune=cortex-a57 -marm -mfpu=neon-vfpv4 -mfloat-abi=softfp
CPU0_CFLAGS = $(CPU0_ARCH) -Ofast -ffreestanding -fno-builtin -fno-stack-protector -fno-pic \
		-ffunction-sections -fdata-sections -std=gnu11 \
		-Wall -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable \
		$(CUSTOMDEFINES) -DNYX_CPU0_IMAGE -DBDK_HW_EXTRA_DEINIT \
		$(BDKINC) -I../bdk/libs -I../bdk/libs/lvgl -Iccplex
CPU0_LDFLAGS = $(CPU0_ARCH) -nostdlib -T ccplex/cpu0.ld -Wl,--gc-sections

TRACK_CPU0 = $(CPU0_BUILDDIR)/.cflags

$(CPU0_BUILDDIR):
	@mkdir -p "$(CPU0_BUILDDIR)"

$(TRACK_CPU0): | $(CPU0_BUILDDIR)
	@echo '$(CPU0_CFLAGS)' | cmp -s - $@ || echo '$(CPU0_CFLAGS)' > $@

$(CPU0_BUILDDIR)/%.o: %.c $(TRACK_CPU0) | $(CPU0_BUILDDIR)
	@$(NYXECHO) Building $@
	@$(CC) $(CPU0_CFLAGS) -MMD -MP -c $< -o $@

$(CPU0_BUILDDIR)/%.o: %.S $(TRACK_CPU0) | $(CPU0_BUILDDIR)
	@$(NYXECHO) Building $@
	@$(CC) $(CPU0_CFLAGS) -MMD -MP -c $< -o $@

$(CPU0_BUILDDIR)/cpu0.elf: $(CPU0_OBJS)
	@$(CC) $(CPU0_LDFLAGS) $(CPU0_OBJS) -lgcc -o $@

$(CPU0_BUILDDIR)/cpu0.bin: $(CPU0_BUILDDIR)/cpu0.elf
	@$(OBJCOPY) -S -O binary $< $@
	@echo "CPU0 image: $$(wc -c < $@) Bytes"

$(BUILDDIR)/cpu0_blob.o: $(CPU0_BUILDDIR)/cpu0.bin

-include $(CPU0_OBJS:.o=.d)

.PHONY: all clean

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
