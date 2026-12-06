# HABABAM SINIFI ARCADE - PS3 (PSL1GHT) Makefile
#
# Gerekli ortam degiskenleri (ps3toolchain kurulumundan sonra):
#   export PS3DEV=/usr/local/ps3dev
#   export PSL1GHT=$(PS3DEV)
#   export PATH=$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin
#
#   make          -> hababam.self (derleme testi)
#   make pkg      -> hababam.pkg  (PS3'e Package Manager ile kurulur)
#                    + HABA00001/ klasoru (FTP ile /dev_hdd0/game/ icine atilir)

ifeq ($(strip $(PSL1GHT)),)
$(error PSL1GHT ortam degiskeni ayarli degil)
endif
ifeq ($(strip $(PS3DEV)),)
$(error PS3DEV ortam degiskeni ayarli degil)
endif

TARGET    := hababam
APPID     := HABA00001
CONTENTID := UP0001-$(APPID)_00-0000000000000000
TITLE     := Hababam Sinifi Arcade

CC    := ppu-gcc
STRIP := ppu-strip

# PSL1GHT araclari (sprxlinker, make_self_npdrm, sfo.py, pkg.py) toolchain
# surumune gore farkli klasorlerde olabiliyor. Sirayla aranir.
TOOLDIRS := $(PS3DEV)/bin $(PSL1GHT)/host/bin $(PSL1GHT)/bin $(PS3DEV)/host/bin
findtool = $(firstword $(foreach d,$(TOOLDIRS),$(wildcard $(d)/$(1))) $(shell which $(1) 2>/dev/null))

SPRXLINKER := $(call findtool,sprxlinker)
MAKESELF   := $(or $(call findtool,make_self),$(call findtool,fself.py))
MAKENPDRM  := $(or $(call findtool,make_self_npdrm),$(call findtool,fself.py))
SFOPY      := $(call findtool,sfo.py)
PKGPY      := $(call findtool,pkg.py)
SFOXML     := $(or $(call findtool,sfo.xml),$(firstword $(shell find $(PS3DEV) $(PSL1GHT) -name sfo.xml 2>/dev/null)))

CFLAGS  := -O2 -Wall -mcpu=cell -std=gnu99 \
           -DHI_PATH='"/dev_hdd0/game/$(APPID)/USRDIR/hiscore.dat"' \
           -I$(PSL1GHT)/ppu/include -I$(PS3DEV)/portlibs/ppu/include
LDFLAGS := -L$(PSL1GHT)/ppu/lib -L$(PS3DEV)/portlibs/ppu/lib
LIBS    := -lrsx -lgcm_sys -lio -lsysutil -lrt -llv2 -lm

SRC := main_ps3.c game.c

all: $(TARGET).self

$(TARGET).elf: $(SRC) game.h
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS) $(LIBS)

$(TARGET).stripped.elf: $(TARGET).elf
	$(STRIP) $< -o $@
	$(SPRXLINKER) $@

# Duz (NPDRM'siz) self - HEN/CFW'de dogrudan denemek icin
$(TARGET).self: $(TARGET).stripped.elf
	$(MAKESELF) $< $@

pkg: $(TARGET).stripped.elf ICON0.PNG
	@echo "== Araclar =="
	@echo "sprxlinker : $(SPRXLINKER)"
	@echo "make_self  : $(MAKENPDRM)"
	@echo "sfo.py     : $(SFOPY)"
	@echo "pkg.py     : $(PKGPY)"
	@echo "sfo.xml    : $(SFOXML)"
	rm -rf $(APPID) $(TARGET).pkg
	mkdir -p $(APPID)/USRDIR
	cp ICON0.PNG $(APPID)/ICON0.PNG
	$(MAKENPDRM) $(TARGET).stripped.elf $(APPID)/USRDIR/EBOOT.BIN $(CONTENTID)
	$(SFOPY) --title "$(TITLE)" --appid "$(APPID)" \
		-f $(SFOXML) $(APPID)/PARAM.SFO
	$(PKGPY) --contentid $(CONTENTID) $(APPID) $(TARGET).pkg
	@echo "==> $(TARGET).pkg ve $(APPID)/ klasoru hazir"

clean:
	rm -rf $(TARGET).elf $(TARGET).stripped.elf $(TARGET).self $(TARGET).pkg $(APPID)

.PHONY: all pkg clean
