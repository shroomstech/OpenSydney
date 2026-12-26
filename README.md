# OpenSydney

OpenSydney (codename: **queenstown**) is a monolithic, 64-bit x86_64 FOSS hobby operating system.

The kernel runs in 64-bit long mode. A small 32-bit multiboot bootstrap starts the
machine, enables PAE/paging/long mode, and jumps into the 64-bit kernel.

## Build & Run

Make sure you have `gcc` (with `-m64` support), `nasm`, `ld`, `objcopy`, and
`qemu-system-x86_64` installed, then run:

```bash
make clean && make run
```

Build outputs:

- `build/kernel64.elf` - the linked x86_64 kernel (loaded at `0x00200000`).
- `build/kernel64.bin` - flattened copy embedded into the bootstrap.
- `build/opensydney.elf` - 32-bit multiboot ELF that QEMU/GRUB can load; it
  contains the bootstrap and the 64-bit kernel image.

See [`docs/X86_64.md`](docs/X86_64.md) for the port/boot overview and
[`docs/INTERRUPTS.md`](docs/INTERRUPTS.md) for the IDT/ISR/PIC guide.
