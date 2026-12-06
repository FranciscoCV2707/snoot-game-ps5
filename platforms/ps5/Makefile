TARGET = snoot_ps5
SRC = /src
OUT = /src/build/ps5

PS5_SDK ?= /opt/ps5-payload-sdk
CC = $(PS5_SDK)/bin/prospero-clang
LD = $(PS5_SDK)/bin/prospero-clang
SDL2_CONFIG = $(PS5_SDK)/bin/sdl2-config

# games/snoot/hd/ solo entra en los builds HD: el wildcard de PSP/Vita/PS2 no debe enlazar los menus HD (T-973).
SRCS = $(wildcard $(SRC)/engine/core/*.c) \
       $(wildcard $(SRC)/engine/app/*.c) \
       $(wildcard $(SRC)/engine/modules/*.c) \
       $(wildcard $(SRC)/games/snoot/*.c) \
       $(wildcard $(SRC)/games/snoot/hd/*.c) \
       $(wildcard $(SRC)/platforms/ps5/*.c) \
       $(wildcard $(SRC)/platforms/sdl/*.c)
# hello_sdl.c es la prueba minima del toolchain (T-881): tiene su propio main y solo se
# compila dentro de la imagen Docker, no en el juego.
SRCS := $(filter-out $(SRC)/platforms/ps5/hello_sdl.c,$(SRCS))
OBJDIR = $(OUT)/obj$(if $(filter 1,$(VN_TRACE)),-trace)
OBJS = $(patsubst $(SRC)/%.c,$(OBJDIR)/%.o,$(SRCS))

# Marca de PS5 (ps5-payload-sdk / Prospero): la define el build, como -D__ORBIS__ en PS4
# (platforms/ps4/Makefile:36). El fork de SDL no la define solo (T-882).
CFLAGS += -D__PROSPERO__ -std=c99 -Wall -Wextra -Wno-unused-parameter -pedantic -O2 -fPIC
# Menu 16:9 del original (como en PS4, T-865): da tambien el acorde L1+R1+SELECT del menu de desarrollo
CFLAGS += -DVN_VITA_NATIVE_MENU
# Nombre a 45 px (variante 2 del atlas ps5) junto al dialogo de 42: gui.rpy:97,101 sin escalar
CFLAGS += -DVN_FONT_VARIANTS
# Audio nativo OGG/PCM del perfil (NATIVE.AUD); lo decodifica libvorbisfile (T-907)
CFLAGS += -DVN_NATIVE_AUDIO
# sdl2-config --cflags trae -I<prefijo>/include/SDL2 (para #include <SDL.h>); el backend incluye
# <SDL2/SDL.h>, asi que se suma el prefijo pelado. No se toca el codigo compartido.
CFLAGS += -I$(PS5_SDK)/include
CFLAGS += $(shell $(SDL2_CONFIG) --cflags)
# Variable aparte porque pasar CFLAGS= en la linea de make anularia las de arriba (la vista va por build.py).
CFLAGS += $(EXTRA_CFLAGS)
CFLAGS += -iquote $(SRC)/engine/core -iquote $(SRC)/engine/platform -iquote $(SRC)/engine/app \
          -iquote $(SRC)/engine/modules -iquote $(SRC)/games/snoot -iquote $(SRC)/games/snoot/hd \
          -iquote $(SRC)/platforms/sdl -iquote $(OUT)/generated

ifeq ($(VN_TRACE),1)
CFLAGS += -DVN_TRACE
endif

# prospero-clang enlaza solo crt1.o, -lc, -lSceLibcInternal, -lSceNet y -lkernel_web; el resto
# (SDL2 estatica, Sce* de video/audio/mando y samplerate) lo da sdl2-config --libs, mas
# -lvorbisfile -lvorbis -logg para audio_native.c (igual que PS3, T-808).
LDFLAGS = $(shell $(SDL2_CONFIG) --libs) -lvorbisfile -lvorbis -logg

all: $(OUT)/$(TARGET).elf

$(OUT)/$(TARGET).elf: $(OBJS)
	@mkdir -p $(dir $@)
	$(LD) $(OBJS) -o $@ $(LDFLAGS)

$(OBJDIR)/%.o: $(SRC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

# Recompila cuando cambia un header (sdl_target.h, vm.h...), no solo el .c
-include $(OBJS:.o=.d)

clean:
	rm -rf $(OUT)/obj $(OUT)/obj-trace $(OUT)/$(TARGET).elf
