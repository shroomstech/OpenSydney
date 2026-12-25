# Toolchain & flags for 32-bit freestanding OpenSydney kernel
CC      ?= gcc
AS      ?= nasm
LD      ?= ld
QEMU    ?= qemu-system-i386

INCLUDES := -Icore -Icore/sylibc/include -Icore/bin
CFLAGS   := -m32 -ffreestanding -fno-builtin -fno-stack-protector \
            -nostdinc -Wall -Wextra -Werror $(INCLUDES)
ASFLAGS  := -f elf32
LDFLAGS  := -m elf_i386 -T linker.ld

# Sources
C_SRCS := \
	core/kernel.c \
	core/shell.c \
	core/bin/commands.c \
	core/bin/help.c \
	core/bin/clear.c \
	core/bin/echo.c \
	core/bin/katifetch.c \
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
	core/sylibc/errno.c

ASM_SRCS := \
	boot/boot.asm

C_OBJS   := $(C_SRCS:.c=.o)
ASM_OBJS := $(ASM_SRCS:.asm=.o)
OBJS     := $(ASM_OBJS) $(C_OBJS)

TARGET   := build/opensydney.elf

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJS) linker.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	@mkdir -p $(dir $@)
	nasm $(ASFLAGS) $< -o $@

run: $(TARGET)
	$(QEMU) -kernel $(TARGET)

clean:
	rm -rf $(OBJS) $(TARGET) build
