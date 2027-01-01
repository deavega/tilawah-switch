# Tilawah untuk Nintendo Switch. Perlu devkitA64 dan libnx (devkitPro).
ifeq ($(strip $(DEVKITPRO)),)
$(error "Setel DEVKITPRO dulu, misalnya export DEVKITPRO=/opt/devkitpro")
endif
APP_TITLE   := Tilawah
APP_AUTHOR  := deavega
APP_VERSION := 1.8
APP_ICON    := $(CURDIR)/meta/icon.jpg
include $(DEVKITPRO)/libnx/switch_rules
ARCH    := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CFLAGS  := -g -O2 -Wall -Wno-misleading-indentation -Wno-format-truncation -ffunction-sections $(ARCH) -D__SWITCH__ -I$(LIBNX)/include
LDFLAGS := -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -L$(LIBNX)/lib
OBJ     := $(addprefix build/,main.o app.o gambar.o salat.o)
Tilawah.nro: build/Tilawah.elf meta/icon.jpg romfs/quran.dat romfs/contoh.mur
	nacptool --create "$(APP_TITLE)" "$(APP_AUTHOR)" "$(APP_VERSION)" build/Tilawah.nacp
	elf2nro $< $@ --icon=$(APP_ICON) --nacp=build/Tilawah.nacp --romfsdir=romfs
build/Tilawah.elf: $(OBJ)
	$(CC) $(LDFLAGS) $^ -lnx -lm -o $@
build/%.o: src/%.c $(wildcard src/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@
clean:
	rm -rf build Tilawah.nro
.PHONY: clean
