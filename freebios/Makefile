BIN_ARM7 = drastic_bios_arm7
BIN_ARM9 = drastic_bios_arm9

.PHONY: all
all:
	$(CC) bios_common.S -DBIOS_ARM7 -march=armv4 -c -Wa,-asl=$(BIN_ARM7).list -o $(BIN_ARM7).o
	$(CC) bios_common.S -DBIOS_ARM9 -march=armv5t -c -Wa,-asl=$(BIN_ARM9).list -o $(BIN_ARM9).o
	$(OBJCOPY) -O binary $(BIN_ARM7).o $(BIN_ARM7).bin
	$(OBJCOPY) -O binary $(BIN_ARM9).o $(BIN_ARM9).bin

.PHONY: clean
clean:
	rm -f $(BIN_ARM7).bin $(BIN_ARM7).o $(BIN_ARM9).bin $(BIN_ARM9).o

