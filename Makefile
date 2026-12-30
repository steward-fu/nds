#   make                       build for xt897 (default)
#   make MOD=ut                build and run unit tests
#   make rel REL_VER=1.0       pack drastic_$(MOD)_$(REL_VER).zip
#   make clean

MOD     ?= xt897
CROSS   ?=
HOST    ?= arm-linux
REL_VER ?=

export CC      = $(CROSS)gcc
export AR      = $(CROSS)ar
export AS      = $(CROSS)as
export LD      = $(CROSS)ld
export CXX     = $(CROSS)g++
export OBJCOPY = $(CROSS)objcopy

LIB_DIR  = drastic/hack/lib
BIOS_DIR = drastic/system

ifeq ($(MOD),xt897)
	MOD_CFLAGS  += -O2
	MOD_CFLAGS  += -DXT897
	#MOD_CFLAGS += -DPFC
	MOD_CFLAGS  += -Wl,--no-undefined
	MOD_CFLAGS  += -mcpu=cortex-a9
	MOD_CFLAGS  += -mtune=cortex-a15
	MOD_CFLAGS  += -mfpu=neon-vfpv4
	MOD_CFLAGS  += -marm
	MOD_LDFLAGS += -ljson-c
else ifeq ($(MOD),ut)
	MOD_CFLAGS  += -DUT
	MOD_CFLAGS  += -Iut/src
	MOD_CFLAGS  += -Iut/extras/memory/src
	MOD_CFLAGS  += -Iut/extras/fixture/src
	MOD_CFLAGS  += -fsanitize=leak
	MOD_CFLAGS  += -fsanitize=address
	MOD_CFLAGS  += -ggdb
	MOD_CFLAGS  += -Iinc/mini
	MOD_LDFLAGS += -lasan
	MOD_LDFLAGS += -lubsan
	MOD_LDFLAGS += -ljson-c
else
	$(error Unknown MOD '$(MOD)', use MOD=xt897 or MOD=ut)
endif

ifneq ($(MOD),ut)
	ASM = 1
endif

LIBCOMMON = common/libcommon.so
LIBDTR    = detour/libdtr.so
LIBASOUND = alsa/libasound.so.2
LIBSDL2   = sdl2/build/.libs/libSDL2-2.0.so.0
BIOS7     = freebios/drastic_bios_arm7.bin
BIOS9     = freebios/drastic_bios_arm9.bin

INSTALLED  = $(LIB_DIR)/libcommon.so
INSTALLED += $(LIB_DIR)/libdtr.so
INSTALLED += $(LIB_DIR)/libasound.so.2
INSTALLED += $(LIB_DIR)/libSDL2-2.0.so.0
INSTALLED += $(BIOS_DIR)/drastic_bios_arm7.bin
INSTALLED += $(BIOS_DIR)/drastic_bios_arm9.bin

.PHONY: all
all: assets $(INSTALLED)
ifeq ($(MOD),ut)
	all: ut
endif

MOD_STAMP = .mod
$(MOD_STAMP): FORCE
	@echo "$(MOD)" | cmp -s - $@ || echo "$(MOD)" > $@

.PHONY: FORCE
FORCE:

$(LIB_DIR) $(BIOS_DIR):
	mkdir -p $@

.PHONY: assets
assets: | $(LIB_DIR) $(BIOS_DIR)
ifneq ($(MOD),ut)
	cp -Lr assets/$(MOD)/* drastic/ || true
endif

$(LIB_DIR)/libcommon.so: $(LIBCOMMON) | $(LIB_DIR)
	cp $< $@
$(LIB_DIR)/libdtr.so: $(LIBDTR) | $(LIB_DIR)
	cp $< $@
$(LIB_DIR)/libasound.so.2: $(LIBASOUND) | $(LIB_DIR)
	cp $< $@
$(LIB_DIR)/libSDL2-2.0.so.0: $(LIBSDL2) | $(LIB_DIR)
	cp $< $@
$(BIOS_DIR)/drastic_bios_arm7.bin: $(BIOS7) | $(BIOS_DIR)
	cp $< $@
$(BIOS_DIR)/drastic_bios_arm9.bin: $(BIOS9) | $(BIOS_DIR)
	cp $< $@

COMMON_SRC = common/common.c $(if $(ASM),common/common.S)

$(LIBCOMMON): $(COMMON_SRC) common/common.h $(MOD_STAMP)
	$(CC) $(COMMON_SRC) -o $@ $(MOD_CFLAGS) -Icommon $(MOD_LDFLAGS) -fPIC -shared

DETOUR_SRC = detour/hook.c detour/pfc.c $(if $(ASM),detour/hook.S)

$(LIBDTR): $(DETOUR_SRC) $(wildcard detour/*.h) $(LIBCOMMON) $(MOD_STAMP)
	$(CC) $(DETOUR_SRC) -o $@ $(MOD_CFLAGS) -Icommon $(MOD_LDFLAGS) \
		-fpic -shared -Lcommon -ldl -lcommon -lpthread

ALSA_SRC = alsa/snd.c alsa/xt897_ctl.c

$(LIBASOUND): $(ALSA_SRC) alsa/snd.h $(LIBDTR) $(LIBCOMMON) $(MOD_STAMP)
	$(CC) $(ALSA_SRC) -o $@ $(MOD_CFLAGS) -Idetour -Icommon $(MOD_LDFLAGS) \
		-fpic -shared -lpthread -lm -Ldetour -ldtr -Lcommon -lcommon

freebios/drastic_bios_arm7.o: freebios/bios_common.S
	$(CC) $< -DBIOS_ARM7 -march=armv4 -c -o $@

freebios/drastic_bios_arm9.o: freebios/bios_common.S
	$(CC) $< -DBIOS_ARM9 -march=armv5t -c -o $@

freebios/%.bin: freebios/%.o
	$(OBJCOPY) -O binary $< $@

SDL2_CFG += --enable-video
SDL2_CFG += --disable-video-x11
SDL2_CFG += --disable-video-vulkan
SDL2_CFG += --disable-video-opengl
SDL2_CFG += --disable-video-opengles
SDL2_CFG += --disable-video-opengles2
SDL2_CFG += --disable-hidapi-joystick

sdl2/Makefile: $(MOD_STAMP)
	if [ -f sdl2/Makefile ]; then $(MAKE) -C sdl2 distclean > /dev/null 2>&1 || true; fi
	cd sdl2 && ./autogen.sh && MOD=$(MOD) ./configure $(SDL2_CFG) --host=$(HOST)
	touch $@

$(LIBSDL2): sdl2/Makefile $(LIBDTR) $(LIBCOMMON) FORCE
	$(MAKE) -C sdl2 $(if $(findstring j,$(firstword -$(MAKEFLAGS))),,-j4)

UT_CASES = ut/cases.c
UT_SRC   = ut/main.c $(UT_CASES) ut/src/unity.c \
           ut/extras/memory/src/unity_memory.c ut/extras/fixture/src/unity_fixture.c
UT_LIBS  = ut/libdtr.so ut/libcommon.so ut/libasound.so.2 ut/libSDL2-2.0.so.0

UT_GROUPS = common:common/common.c \
            detour:detour/hook.c \
            alsa:alsa/snd.c \
            sdl2_event:sdl2/src/video/nds/nds_event.c \
            sdl2_video:sdl2/src/video/nds/nds_video.c \
            sdl2_joystick:sdl2/src/joystick/nds/nds_joy.c \
            sdl2_render:sdl2/src/render/nds/nds_render.c

$(UT_CASES): $(foreach g,$(UT_GROUPS),$(word 2,$(subst :, ,$(g))))
	@echo "#include \"unity_fixture.h\"" > $@
	@$(foreach g,$(UT_GROUPS), \
		echo "TEST_GROUP_RUNNER($(word 1,$(subst :, ,$(g))))" >> $@; \
		echo "{" >> $@; \
		grep 'TEST(' $(word 2,$(subst :, ,$(g))) | sed 's/TEST/RUN_TEST_CASE/g' >> $@; \
		echo "}" >> $@;)

ut/libcommon.so: $(LIBCOMMON)
	cp $< $@
ut/libdtr.so: $(LIBDTR)
	cp $< $@
ut/libasound.so.2: $(LIBASOUND)
	cp $< $@
ut/libSDL2-2.0.so.0: $(LIBSDL2)
	cp $< $@

ut/ut: $(UT_SRC) $(UT_LIBS) $(MOD_STAMP)
	cd ut && $(CC) $(subst -Iinc/,-I../inc/,$(subst -Iut/,-I,$(MOD_CFLAGS))) -ggdb \
		-Isrc -Iextras/memory/src -Iextras/fixture/src \
		-o ut $(patsubst ut/%,%,$(UT_SRC)) $(MOD_LDFLAGS) \
		-Wl,-rpath . -Wl,-rpath-link . -Wl,--no-undefined \
		libdtr.so libcommon.so libasound.so.2 libSDL2-2.0.so.0

.PHONY: ut
ut: ut/ut
	@mkdir -p ut/system
	cd ut && LD_LIBRARY_PATH=. ./ut -v
	@rm -rf ut/system

.PHONY: rel
rel:
	zip -r drastic_$(MOD)_$(REL_VER).zip drastic

.PHONY: clean
clean:
	cd sdl2 && $(MAKE) distclean > /dev/null 2>&1 || true
	rm -f $(LIBCOMMON) $(LIBDTR) $(LIBASOUND)
	rm -f freebios/*.o freebios/*.bin
	rm -f ut/ut $(UT_CASES) $(UT_LIBS) ut/res/nds.cfg
	rm -rf ut/system
	rm -f $(MOD_STAMP)
	rm -rf $(LIB_DIR)
	rm -rf $(BIOS_DIR)
	rm -rf sdl2/Makefile
	rm -rf sdl2/configure
	rm -rf drastic/vol
	rm -rf drastic/config
	rm -rf drastic/backup
	rm -rf drastic/icon.png
	rm -rf drastic/cpuclock
	rm -rf drastic/launch.sh
	rm -rf drastic/savestates
	rm -rf drastic/config.json
	rm -rf drastic/hack/hack.cfg
	rm -rf drastic/input_capture_crash.ir
