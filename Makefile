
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

ROOT ?= $(CURDIR)
export ROOT

ARCH := -march=armv5te -mtune=arm946e-s -mthumb

CFLAGS := -g -Wall -O2 -ffunction-sections -fdata-sections $(ARCH)
CFLAGS += $(INCLUDE) -DARM9 -D__NDS__ -I$(DEVKITPRO)/calico/include

ASFLAGS := $(ARCH)
LDFLAGS = -specs=ds_arm9.specs -g $(ARCH)

LIBS := -lnds9
LIBDIRS := $(LIBNDS)

GRITFLAGS := -gB8 -gT -m!

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(ROOT)/$(TARGET)
export VPATH := $(ROOT)/$(SOURCES)
export DEPSDIR := $(ROOT)/$(BUILD)

CFILES := $(notdir $(wildcard $(ROOT)/$(SOURCES)/*.c))
GFXFILES := $(notdir $(wildcard $(ROOT)/$(GFX)/*.png))
GFXSFILES := $(GFXFILES:.png=.s)

export LD := $(CC)
export OFILES := $(CFILES:.c=.o) $(GFXSFILES:.s=.o)

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(ROOT)/$(dir)) \
$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
-I$(ROOT)/$(BUILD) \
-I$(ROOT)/$(GFX)

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean

$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(ROOT)/Makefile

clean:
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).nds

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).nds: $(OUTPUT).elf

$(OUTPUT).elf: $(OFILES)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@

%.s: $(ROOT)/$(GFX)/%.png
	grit $< $(GRITFLAGS) -o $(basename $@)

%.o: %.s
	$(CC) $(ASFLAGS) -c $< -o $@

-include $(DEPENDS)

endif
