EE_BIN  = thelogicgame.elf
EE_OBJS = src/main.o src/gfx.o src/input.o src/grid.o
EE_LIBS = -lpad -lgskit -ldmakit -lgraph -lpatches

EE_INCS   += -Isrc
EE_CFLAGS += -O2 -G0 -Wall -Wextra

PS2HOST ?= 192.168.0.10

all: $(EE_BIN)

clean:
	rm -f src/*.o $(EE_BIN)

run: $(EE_BIN)
	ps2client -h $(PS2HOST) execee host:$(EE_BIN)

.PHONY: all clean run

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal