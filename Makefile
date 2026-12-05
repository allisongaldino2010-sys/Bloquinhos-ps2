EE_BIN = bloquinhos.elf
EE_OBJS = main.o
EE_LIBS = -lgraph, -ldraw, -lmath3d, -lpacket -ldma -lpad -lm

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
