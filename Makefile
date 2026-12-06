ifeq ($(strip $(DEVKITPRO)),)
$(error DEVKITPRO is not set)
endif
include $(DEVKITPRO)/ds_rules
TARGET := PapersPleaseDS
BUILD := build
SOURCES := source
INCLUDES := include
CFILES := $(notdir $(wildcard $(SOURCES)/*.c))
OFILES := $(CFILES:.c=.o)
export VPATH := $(CURDIR)/$(SOURCES)
export DEPSDIR := $(CURDIR)/$(BUILD)
ARCH := -mthumb -mthumb-interwork
CFLAGS := -g -Wall -O2 -ffunction-sections -fdata-sections -DARM9 -D__NDS__ -I$(CURDIR)/$(INCLUDES)
LDFLAGS = -specs=ds_arm9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)
LIBS := -lnds9
ifneq ($(BUILD),$(notdir $(CURDIR)))
.PHONY: all clean
all: $(BUILD)
$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile
clean:
	@rm -rf $(BUILD) $(TARGET).nds $(TARGET).elf
else
.PHONY: all
all: $(TARGET).nds
$(TARGET).elf: $(OFILES)
$(TARGET).nds: $(TARGET).elf
endif
