.SUFFIXES:
ifeq ($(strip $(DEVKITARM)),)
$(error Set DEVKITARM)
endif
include $(DEVKITARM)/ds_rules

.RECIPEPREFIX := >

TARGET := dsremote
GAME_TITLE := DS Remote
GAME_SUBTITLE1 := Colors and images
GAME_SUBTITLE2 := over WiFi

ARCH := -march=armv5te -mtune=arm946e-s
CFLAGS := -O2 -Wall -ffunction-sections -fdata-sections $(ARCH) -I$(LIBNDS)/include $(_EXTRADEFS) -DARM9
LDFLAGS := -specs=$(CALICO)/share/ds9.specs $(ARCH) -Wl,--gc-sections -L$(CALICO)/share -L$(LIBNDS)/lib -L$(CALICO)/lib
LIBS := -ldswifi9 -lnds9 -lcalico_ds9

all: $(TARGET).nds

$(TARGET).elf: main.c
> $(CC) $(CFLAGS) main.c -o $@ $(LDFLAGS) $(LIBS)

clean:
> rm -f $(TARGET).elf $(TARGET).nds
