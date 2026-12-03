
.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error Please install devkitARM)
endif

include $(DEVKITARM)/ds_rules

TARGET := FlipanteAventura
BUILD := build
SOURCES := source
INCLUDES := include
GFX := source/gfx

ARCH := -march=armv5te -mtune=arm946e-s -mthumb

CFLAGS := -g -Wall -O2 -ffunction-sections -fdata-sections $(ARCH)
CFLAGS += $(INCLUDE) -DARM9

ASFLAGS := $(ARCH)

LDFLAGS = -specs=ds_arm9.specs -g $(ARCH)

LIBS := -lnds9
LIBDIRS := $(LIBNDS)

GRITFLAGS := -gB8 -gT -m!

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
GFXFILES := $(foreach dir,$(GFX),$(notdir $(wildcard $(dir)/*.png)))
GFXSFILES := $(GFXFILES:.png=.s)

export LD := $(CC)
export OFILES := $(CFILES:.c=.o) $(GFXSFILES:.s=.o)

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
-I$(CURDIR)/$(BUILD) \
-I$(CURDIR)/$(GFX)

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean

$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).nds

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).nds: $(OUTPUT).elf

$(OUTPUT).elf: $(OFILES)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@

%.s: $(CURDIR)/$(GFX)/%.png
	grit $< $(GRITFLAGS) -o $(basename $<)

%.o: %.s
	$(CC) $(ASFLAGS) -c $< -o $@

-include $(DEPENDS)

endif
