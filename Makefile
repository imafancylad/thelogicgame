EE_BIN  = thelogicgame.elf
EE_OBJS = src/main.o src/gfx.o src/input.o src/grid.o src/entity.o src/rules.o src/font.o

ifeq ($(strip $(GSKIT)),)
  GSKIT := $(PS2DEV)/gsKit
endif

EE_INCS += -Isrc -I$(GSKIT)/include
EE_LIBS  = -lpad -lgskit -ldmakit -lgraph -lpatches -ldebug -lkernel
EE_CFLAGS += -O2 -G0 -Wall -Wextra
EE_LDFLAGS += -L$(GSKIT)/lib

PS2HOST ?= 192.168.0.10

all: $(EE_BIN)

clean:
	rm -f src/*.o $(EE_BIN)

run: $(EE_BIN)
	ps2client -h $(PS2HOST) execee host:$(EE_BIN)

print-vars:
	@echo "PS2DEV = $(PS2DEV)"
	@echo "GSKIT  = $(GSKIT)"
	@echo "EE_INCS = $(EE_INCS)"
	@echo "EE_LDFLAGS = $(EE_LDFLAGS)"

.PHONY: all clean run print-vars

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal