# OpenSydney Interrupts (IDT, ISRs, PIC)

OpenSydney runs in 64-bit long mode (x86_64). This guide covers the interrupt
handling used by the kernel.

## Files

| File | Purpose |
| --- | --- |
| `core/idt.h`, `core/idt.c` | 256-entry 64-bit IDT, gate installation, `lidt` loading |
| `core/isr.h`, `core/isr.c` | Interrupt frame layout, `interrupts_init()`, default handler |
| `core/isr_stubs.asm` | 64-bit assembly stubs for exceptions 0-31 and IRQs 0-15 |
| `core/pic.h`, `core/pic.c` | 8259 PIC remapping and End-Of-Interrupt |

`kernel_main()` calls `interrupts_init()` during boot. It installs the IDT
gates and remaps the PIC.

## How it works

- **IDT**: 256 entries of 16 bytes each. Vectors 0-31 are CPU exceptions;
  vectors 32-47 are the remapped PIC IRQs. Each gate uses kernel code selector
  `0x08` and is a present, ring-0, 64-bit interrupt gate (`0x8E`). Unused
  entries are marked not-present, so jumping to one raises `#GP`.
- **PIC remap**: master PIC vectors start at `0x20` (32), slave PIC vectors
  start at `0x28` (40), with the slave on IRQ2. All IRQ lines are masked after
  remapping.
- **Stubs**: `isr_stubs.asm` pushes a vector number and error code (a dummy `0`
  for exceptions that do not push one), saves all 15 general-purpose registers,
  and calls `isr_handler()` in `core/isr.c`. In 64-bit mode exceptions 8,
  10-14, 17, 21, 29, and 30 push a CPU error code; those use separate stubs.
- **Default handler**:
  - CPU exceptions 0-31 are fatal and call `kernel_panic()` with the exception
    name, vector number, error code, and faulting RIP.
  - IRQ vectors 32-47 send an EOI and return (there are no IRQ drivers yet).
  - Any unexpected vector calls `kernel_panic()`.
- **Return**: the common stub restores registers, drops the vector/error-code
  words, and returns with `iretq`.

Note: interrupts remain disabled (`IF=0`, set by the bootstrap) and the
keyboard is still polled. This is intentional until IRQ handlers are
registered. There is no TSS/IST yet, so a double fault on a bad kernel stack
would still triple-fault.

## Testing

Build and inspect the QEMU PIC state:

```sh
make
qemu-system-x86_64 -kernel build/opensydney.elf -monitor stdio
# in the QEMU monitor:
info pic
```

Expected: `pic0` has `irq_base=20` (32), `pic1` has `irq_base=28` (40), and
`imr=ff` means all IRQs are masked. `info registers` should show `CS64` and
`EFER` with LMA/LME set.

Trigger the fatal-exception path from the shell (64-bit `long` overflow):

```text
sydney> calc (-9223372036854775807-1)/-1
```

Expected: a kernel panic screen showing `CPU Exception 0: Divide Error (#DE)`
with error code and RIP, then the machine halts. `panic <message>` also uses
`kernel_panic()` directly.

Tested with QEMU 11.1.3 (`qemu-system-x86_64`): clean build with
`-Wall -Wextra -Werror`, normal boot and all shell commands work, `#DE` (no
error code) and `#GP` (with CPU error code) both reach the panic handler, and
an IRQ-vector round-trip returns correctly through `iretq`.

## Adding an IRQ handler later

1. Add a handler registration/dispatch table to `isr_handler()`.
2. Unmask the relevant line in `pic_remap()` (or add a `pic_unmask(irq)`
   helper) by clearing its bit in port `0x21` (IRQ0-7) or `0xA1` (IRQ8-15).
3. Enable interrupts with `sti` only after the handlers are installed.
