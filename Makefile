#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment, or use ./build.sh (needs Docker)")
endif

include $(DEVKITARM)/ds_rules

TARGET		:=	rickangelion
BUILD		:=	build
SOURCES		:=	source
DATA		:=
INCLUDES	:=	include
NITRODATA	:=	nitrofiles

# Name shown in DS menus, TWiLight Menu++ and 3DS home-screen forwarders.
# A single line on purpose: devkitPro's default rule would add two subtitle lines.
GAME_TITLE	:=	Evangelion DS
GAME_ICON	:=	$(CURDIR)/../icon.bmp

ARCH	:=	-march=armv5te -mtune=arm946e-s -mthumb

CFLAGS	:=	-g -Wall -O2 -ffunction-sections -fdata-sections $(ARCH)
CFLAGS	+=	$(INCLUDE) -DARM9
ASFLAGS	:=	-g $(ARCH)
LDFLAGS	=	-specs=ds_arm9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS	:= 	-lmm9 -lfat -lnds9
LIBDIRS	:=	$(LIBNDS)

ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------
export TOPDIR	:=	$(CURDIR)
export OUTPUT	:=	$(CURDIR)/$(TARGET)
export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR	:=	$(CURDIR)/$(BUILD)
export NITRO_FILES	:=	$(CURDIR)/$(NITRODATA)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export LD	:=	$(CC)
export OFILES	:=	$(CFILES:.c=.o)
export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) -I$(CURDIR)/$(BUILD)
export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).nds

#---------------------------------------------------------------------------------
else

$(OUTPUT).nds	: 	$(OUTPUT).elf $(shell find $(TOPDIR)/$(NITRODATA)) $(TOPDIR)/icon.bmp $(TOPDIR)/Makefile
	ndstool -c $@ -9 $< $(_ARM7_ELF) -b $(GAME_ICON) "$(GAME_TITLE)" $(_ADDFILES)
	@echo built ... $(notdir $@)
$(OUTPUT).elf	:	$(OFILES)

-include $(DEPSDIR)/*.d

endif
