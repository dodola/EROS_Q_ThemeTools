# Include after the configured Rockbox Makefile with a second -f option.
CRANKLAB := $(BUILDDIR)/apps/plugins/cranklab.rock
CRANKLAB_OBJ = $(BUILDDIR)/cranklab-$(CRANKLAB_PCM)
CRANKLAB_INCLUDES := -I$(CRANKLAB_PORT) -I$(CRANKLAB_STAGE)/include \
    -I$(CRANKLAB_STAGE)/runtime/src -I$(CRANKLAB_STAGE)/lua -I$(CRANKLAB_STAGE)/zlib
CRANKLAB_FLAGS := -std=gnu11 -O2 -DLUA_32BITS=1 -DCRANK_ESP32=1 \
    -ffunction-sections -fdata-sections $(CRANKLAB_INCLUDES)

CRANKLAB_RUNTIME := pd_display pd_file pd_geometry pd_graphics pd_import pd_input \
    pd_menu pd_modules pd_sdkmenu pd_sound pd_sprite pd_system pd_audio_stream
CRANKLAB_ZLIB := adler32 crc32 inflate inftrees inffast uncompr zutil
CRANKLAB_LUA := $(filter-out lua luac onelua,$(basename $(notdir $(wildcard $(CRANKLAB_STAGE)/lua/*.c))))
CRANKLAB_OBJECTS = $(CRANKLAB_OBJ)/plugin.o \
    $(addprefix $(CRANKLAB_OBJ)/runtime/,$(addsuffix .o,$(CRANKLAB_RUNTIME))) \
    $(addprefix $(CRANKLAB_OBJ)/embedded/,micro_runtime.o pdz_micro.o) \
    $(addprefix $(CRANKLAB_OBJ)/lua/,$(addsuffix .o,$(CRANKLAB_LUA))) \
    $(addprefix $(CRANKLAB_OBJ)/zlib/,$(addsuffix .o,$(CRANKLAB_ZLIB)))

ifdef APP_TYPE
    CRANKLAB_FLAGS += -fPIC -fvisibility=hidden -D_DEFAULT_SOURCE -DSIMULATOR
    CRANKLAB_OBJECTS += $(CRANKLAB_OBJ)/sim_support.o
    CRANKLAB_PCM ?= sdl
    ifeq ($(CRANKLAB_PCM),sdl)
        CRANKLAB_SDL_AUDIO := -DCRANKLAB_SYSTEM_SDL $(shell pkg-config --cflags sdl2 SDL2_mixer)
        $(CRANKLAB): PLUGINLDFLAGS += $(shell pkg-config --libs sdl2 SDL2_mixer)
    endif
    $(CRANKLAB): PLUGINLDFLAGS += -lm
else
    CRANKLAB_PCM := rockbox
    CRANKLAB_FLAGS += -march=mips32r2 -msoft-float -G0 -mno-mips16 -mno-long-calls \
        -mno-abicalls -fno-pic -I$(CRANKLAB_PORT)/libc/include -isystem $(CRANKLAB_NEWLIB)/include
    CRANKLAB_LIBS := $(SETJMPLIB) $(CRANKLAB_NEWLIB)/lib/libm.a $(CRANKLAB_NEWLIB)/lib/libc.a
    CRANKLAB_OBJECTS += $(CRANKLAB_OBJ)/crank_rb_host.o $(CRANKLAB_OBJ)/crank_rb_posix.o \
        $(CRANKLAB_OBJ)/native_support.o
    $(CRANKLAB): PLUGINLDFLAGS += -Wl,--wrap=exit,--wrap=_exit
endif

ifeq ($(CRANKLAB_PCM),rockbox)
    CRANKLAB_FLAGS := -I$(CRANKLAB_PORT)/audio $(CRANKLAB_FLAGS)
    $(CRANKLAB_OBJ)/plugin.o: CRANKLAB_PLUGIN_FLAGS += -DCRANKLAB_ROCKBOX_PCM
    CRANKLAB_OBJECTS += $(CRANKLAB_OBJ)/crank_mixer.o $(CRANKLAB_OBJ)/pcm_convert.o \
        $(CRANKLAB_OBJ)/pcm_rockbox.o
    ifeq ($(CRANKLAB_AUDIO_DIAG),1)
        $(CRANKLAB_OBJ)/plugin.o $(CRANKLAB_OBJ)/pcm_rockbox.o: CRANKLAB_PLUGIN_FLAGS += -DCRANKLAB_AUDIO_DIAG
        $(CRANKLAB_OBJ)/crank_mixer.o: CRANKLAB_FLAGS += -DCRANKLAB_AUDIO_DIAG
    endif
endif

.PHONY: cranklab
cranklab: $(CRANKLAB)

$(CRANKLAB): $(CRANKLAB_OBJECTS) $(PLUGINLINK_LDS) $(PLUGIN_LIBS) $(PLUGIN_CRT0) $(CRANKLAB_LIBS)

$(CRANKLAB_OBJ)/plugin.o: $(CRANKLAB_PORT)/plugin.c $(BUILDDIR)/sysfont.h $(BUILDDIR)/lang_enum.h
	@mkdir -p $(@D) $(dir $(CRANKLAB))
	$(CC) $(PLUGINFLAGS) $(CRANKLAB_PLUGIN_FLAGS) -I$(CRANKLAB_PORT) -I$(CRANKLAB_STAGE)/include -c $< -o $@

$(CRANKLAB_OBJ)/sim_support.o: $(CRANKLAB_PORT)/sim_support.c
	@mkdir -p $(@D)
	$(CC) $(CRANKLAB_FLAGS) -c $< -o $@

$(CRANKLAB_OBJ)/crank_rb_host.o: $(CRANKLAB_PORT)/libc/crank_rb_host.c $(BUILDDIR)/sysfont.h $(BUILDDIR)/lang_enum.h
	@mkdir -p $(@D)
	$(CC) $(PLUGINFLAGS) -c $< -o $@

$(CRANKLAB_OBJ)/crank_rb_posix.o: $(CRANKLAB_PORT)/libc/crank_rb_posix.c
	@mkdir -p $(@D)
	$(CC) $(CRANKLAB_FLAGS) -c $< -o $@

$(CRANKLAB_OBJ)/native_support.o: $(CRANKLAB_PORT)/native_support.c
	@mkdir -p $(@D)
	$(CC) $(CRANKLAB_FLAGS) -c $< -o $@

$(CRANKLAB_OBJ)/pcm_rockbox.o: $(CRANKLAB_PORT)/audio/pcm_rockbox.c $(BUILDDIR)/sysfont.h $(BUILDDIR)/lang_enum.h
	@mkdir -p $(@D)
	$(CC) $(PLUGINFLAGS) $(CRANKLAB_PLUGIN_FLAGS) -c $< -o $@

$(CRANKLAB_OBJ)/%.o: $(CRANKLAB_PORT)/audio/%.c
	@mkdir -p $(@D)
	$(CC) $(CRANKLAB_FLAGS) -c $< -o $@

$(CRANKLAB_OBJ)/runtime/pd_sound.o $(CRANKLAB_OBJ)/runtime/pd_audio_stream.o: CRANKLAB_EXTRA += $(CRANKLAB_SDL_AUDIO)

$(CRANKLAB_OBJ)/runtime/%.o: $(CRANKLAB_STAGE)/runtime/src/%.c
	@mkdir -p $(@D)
	$(CC) $(CRANKLAB_FLAGS) $(CRANKLAB_EXTRA) -c $< -o $@

$(CRANKLAB_OBJ)/embedded/%.o: $(CRANKLAB_STAGE)/esp32/src/%.c
	@mkdir -p $(@D)
	$(CC) $(CRANKLAB_FLAGS) -c $< -o $@

$(CRANKLAB_OBJ)/lua/%.o: $(CRANKLAB_STAGE)/lua/%.c
	@mkdir -p $(@D)
	$(CC) $(CRANKLAB_FLAGS) -c $< -o $@

$(CRANKLAB_OBJ)/zlib/%.o: $(CRANKLAB_STAGE)/zlib/%.c
	@mkdir -p $(@D)
	$(CC) $(CRANKLAB_FLAGS) -c $< -o $@
