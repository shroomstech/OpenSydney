# Toolchain & flags for x86_64 OpenSydney (32-bit multiboot bootstrap -> 64-bit kernel)
CC      ?= gcc
NASM    ?= nasm
LD      ?= ld
OBJCOPY ?= objcopy
QEMU    ?= qemu-system-x86_64

INCLUDES := -Icore -Icore/sylibc/include -Icore/bin
CFLAGS   := -m64 -ffreestanding -fno-builtin -fno-stack-protector \
            -nostdinc -Wall -Wextra -Werror -mno-red-zone -mcmodel=small \
            -fno-pic -fno-pie -fno-asynchronous-unwind-tables \
            -fno-unwind-tables $(INCLUDES)
ASFLAGS64 := -f elf64
ASFLAGS32 := -f elf32
LDFLAGS64 := -m elf_x86_64 -T core/linker64.ld
LDFLAGS32 := -m elf_i386 -T linker.ld

# Sources
C_SRCS := \
	core/kernel.c \
	core/idt.c \
	core/isr.c \
	core/pic.c \
	core/shell.c \
	core/bin/commands.c \
	core/bin/help.c \
	core/bin/clear.c \
	core/bin/echo.c \
	core/bin/uptime.c \
	core/bin/pwdc.c \
	core/bin/about.c \
	core/bin/banner.c \
	core/bin/calc.c \
	core/bin/meminfo.c \
	core/bin/random.c \
	core/bin/reboot.c \
	core/bin/palette.c \
	core/sylibc/string.c \
	core/sylibc/ctype.c \
	core/sylibc/stdlib.c \
	core/sylibc/stdio.c \
	core/sylibc/errno.c \
	core/bin/panic.c \
	core/panic.c

ASM64_SRCS := \
	core/entry.asm \
	core/isr_stubs.asm

C_OBJS     := $(C_SRCS:.c=.o)
ASM64_OBJS := $(ASM64_SRCS:.asm=.o)
BOOT_OBJ   := boot/boot.o

KERNEL64_ELF := build/kernel64.elf
KERNEL64_BIN := build/kernel64.bin
TARGET       := build/opensydney.elf

.PHONY: all run clean

all: $(TARGET)

# 1. Link the 64-bit kernel at its runtime address (0x200000).
$(KERNEL64_ELF): $(ASM64_OBJS) $(C_OBJS) core/linker64.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS64) -o $@ $(ASM64_OBJS) $(C_OBJS)

# 2. Flatten it so it can be embedded in the 32-bit multiboot bootstrap.
$(KERNEL64_BIN): $(KERNEL64_ELF)
	$(OBJCOPY) -O binary $< $@

# 3. Build the 32-bit bootstrap, embedding the 64-bit kernel blob.
$(BOOT_OBJ): boot/boot.asm $(KERNEL64_BIN)
	@mkdir -p $(dir $@)
	$(NASM) $(ASFLAGS32) $< -o $@

# 4. Link the multiboot ELF32 image that QEMU/GRUB can load.
$(TARGET): $(BOOT_OBJ) linker.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS32) -o $@ $(BOOT_OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	@mkdir -p $(dir $@)
	$(NASM) $(ASFLAGS64) $< -o $@

run: $(TARGET)
	$(QEMU) -kernel $(TARGET)

clean:
	rm -rf $(C_OBJS) $(ASM64_OBJS) $(BOOT_OBJ) $(KERNEL64_ELF) $(KERNEL64_BIN) $(TARGET) build
