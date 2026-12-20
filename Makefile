ASM := nasm
CC := gcc
LD := ld
QEMU := qemu-system-i386

CFLAGS := -m32 -ffreestanding -fno-pic -fno-stack-protector -Wall -Wextra

BOOT_SRC := boot/boot.asm
ENTRY_SRC := core/entry.asm
KERNEL_SRC := core/kernel.c
LINKER_SCRIPT := core/linker.ld

BOOT_BIN := boot.bin
ENTRY_OBJ := core/entry.o
KERNEL_OBJ := core/kernel.o
KERNEL_BIN := kernel.bin
PAD_BIN := pad.bin
IMG := os.img

.PHONY: all run clean

all: $(IMG)

$(BOOT_BIN): $(BOOT_SRC)
	$(ASM) -f bin $< -o $@

$(ENTRY_OBJ): $(ENTRY_SRC)
	$(ASM) -f elf32 $< -o $@

$(KERNEL_OBJ): $(KERNEL_SRC)
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL_BIN): $(ENTRY_OBJ) $(KERNEL_OBJ) $(LINKER_SCRIPT)
	$(LD) -m elf_i386 -T $(LINKER_SCRIPT) --oformat binary $(ENTRY_OBJ) $(KERNEL_OBJ) -o $@
	
$(PAD_BIN):
	dd if=/dev/zero bs=512 count=8 of=$@ status=none

$(IMG): $(BOOT_BIN) $(KERNEL_BIN) $(PAD_BIN)
	cat $^ > $@

run: $(IMG)
	$(QEMU) -drive format=raw,file=$(IMG)

clean:
	rm -f $(BOOT_BIN) $(ENTRY_OBJ) $(KERNEL_OBJ) $(KERNEL_BIN) $(PAD_BIN) $(IMG)