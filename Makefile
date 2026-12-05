EE_BIN = bloquinhos.elf
EE_OBJS = main.o
EE_LIBS = -l graph, -l draw, -l math3d, -l packet -l dma -l pad -l m

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
