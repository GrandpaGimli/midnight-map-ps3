TARGET      := midnight-map-ps3
BUILD       := build
SOURCES     := source
INCLUDES    := source
DATA        :=

TITLE       := The Midnight Map
APPID       := MMAP00001
CONTENTID   := UP0001-MMAP00001_00-0000000000000001
TOPDIR      ?= $(CURDIR)
ICON0       := $(TOPDIR)/ICON0.PNG

ifeq ($(strip $(PSL1GHT)),)
$(error Please set PSL1GHT in your environment)
endif

include $(PSL1GHT)/ppu_rules

CFLAGS      += -O2 -Wall -Wextra -std=gnu99 -I$(PSL1GHT)/ppu/include -I$(PORTLIBS)/include -I$(TOPDIR)/source
LDFLAGS     += -L$(PSL1GHT)/ppu/lib -L$(PORTLIBS)/lib
LIBS        := -ltiny3d -lrsx -lgcm_sys -lsysutil -lio -laudio -lm
LD := $(CC)

ifneq ($(BUILD),$(notdir $(CURDIR)))

export TOPDIR   := $(CURDIR)
export OUTPUT   := $(CURDIR)/$(TARGET)
export VPATH    := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR  := $(CURDIR)/$(BUILD)
CFILES          := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export OFILES   := $(CFILES:.c=.o)

.PHONY: all clean pkg-prep

all: $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

pkg-prep:
	@mkdir -p $(BUILD)/pkg/USRDIR/story
	@if [ -f $(CURDIR)/PIC1.PNG ]; then cp -f $(CURDIR)/PIC1.PNG $(BUILD)/pkg/PIC1.PNG; fi
	@cp -f $(CURDIR)/story/*.txt $(BUILD)/pkg/USRDIR/story/ 2>/dev/null || true

$(BUILD):
	@mkdir -p $@

clean:
	@rm -rf $(BUILD) $(TARGET).elf $(TARGET).self $(TARGET).pkg

else

DEPENDS := $(OFILES:.o=.d)

all: $(OUTPUT).elf

$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
