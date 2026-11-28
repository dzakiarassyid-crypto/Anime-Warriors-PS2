EE_BIN = anime_warriors.elf
EE_OBJS = src/main.o
EE_INCS += -I$(PS2SDK)/ports/include -I$(GSKIT)/ee/gs/include -I$(GSKIT)/ee/dma/include
EE_LIBS = -lgskit -ldmakit -lpad -lkernel
EE_LDFLAGS += -L$(GSKIT)/lib

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
