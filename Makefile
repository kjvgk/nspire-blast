GXX      = nspire-g++
LD       = nspire-ld
GENZEHN  = genzehn
MAKEPRG  = make-prg

GXXFLAGS = -Wall -Wextra -marm -O2 -std=c++17 -fno-exceptions -fno-rtti
LDFLAGS  =
ZEHNFLAGS = --name "BlockBlast"

TARGET   = BlockBlast.tns
ELF      = BlockBlast.elf
ZEHN     = BlockBlast.zehn
OBJS     = src/main.o

all: $(TARGET)

src/%.o: src/%.cpp
	$(GXX) $(GXXFLAGS) -c $< -o $@

$(ELF): $(OBJS)
	$(LD) $^ -o $@ $(LDFLAGS)

$(ZEHN): $(ELF)
	$(GENZEHN) --input $^ --output $@ $(ZEHNFLAGS)

$(TARGET): $(ZEHN)
	$(MAKEPRG) $^ $@

clean:
	rm -f src/*.o $(ELF) $(ZEHN) $(TARGET)
