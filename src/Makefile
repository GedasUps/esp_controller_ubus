CFLAGS = -g -Wall 
CPPFLAGS :=-I$(CURDIR)/../../../staging_dir/target-arm_cortex-a7+neon-vfpv4_musl_eabi/usr/include/cjson -I$(CURDIR)/../../../staging_dir/target-arm_cortex-a7+neon-vfpv4_musl_eabi/root-ipq40xx/usr/include

LDFLAGS :=  -L$(CURDIR)/../../../staging_dir/target-arm_cortex-a7+neon-vfpv4_musl_eabi/root-ipq40xx/usr/lib/

SRC := $(wildcard *.c)

OBJ := $(SRC:.c=.o)
LIBS := -lblobmsg_json -lubox -lubus -lserialport -lcjson

OUTPUT = controller

.PHONY: clean all

all: $(OUTPUT)

$(OUTPUT): $(OBJ)
	$(CC) $(CPPFLAGS) $(CFLAGS)  -o $@ $^ $(LDFLAGS) $(LIBS)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS)  -c -o $@ $< 

clean:
	$(RM) $(OUTPUT) $(OBJ)
