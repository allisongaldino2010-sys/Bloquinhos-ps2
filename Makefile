PS2SDK ?= /usr/local/ps2dev/ps2sdk
CC = mips64r5900el-ps2-elf-gcc

CFLAGS = -D_EE -O2 -G0 -Wall -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include
LDFLAGS = -T$(PS2SDK)/ee/startup/linkfile -L$(PS2SDK)/ee/lib
LIBS = -lgraph -ldraw -lpacket -ldma -lpad -lm -lkernel

all: bloquinhos.elf

bloquinhos.elf: main.c
	$(CC) $(CFLAGS) main.c -o bloquinhos.elf $(LDFLAGS) $(LIBS)

clean:
	rm -f bloquinhos.elf
