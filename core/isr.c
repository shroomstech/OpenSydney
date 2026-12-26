#include "isr.h"
#include "idt.h"
#include "pic.h"
#include "panic.h"
#include "stdio.h"

#define ISR_EXCEPTION_COUNT 32
#define ISR_IRQ_COUNT       16
#define ISR_STUB_COUNT      (ISR_EXCEPTION_COUNT + ISR_IRQ_COUNT)

/* Table of stub addresses defined in isr_stubs.asm (32 exceptions + 16 IRQs). */
extern uint64_t isr_stub_table[ISR_STUB_COUNT];

static const char *const exception_names[ISR_EXCEPTION_COUNT] = {
    "Divide Error (#DE)",
    "Debug (#DB)",
    "Non-Maskable Interrupt",
    "Breakpoint (#BP)",
    "Overflow (#OF)",
    "BOUND Range Exceeded (#BR)",
    "Invalid Opcode (#UD)",
    "Device Not Available (#NM)",
    "Double Fault (#DF)",
    "Coprocessor Segment Overrun",
    "Invalid TSS (#TS)",
    "Segment Not Present (#NP)",
    "Stack-Segment Fault (#SS)",
    "General Protection Fault (#GP)",
    "Page Fault (#PF)",
    "Reserved",
    "x87 Floating-Point Exception (#MF)",
    "Alignment Check (#AC)",
    "Machine Check (#MC)",
    "SIMD Floating-Point Exception (#XM)",
    "Virtualization Exception (#VE)",
    "Control Protection Exception (#CP)",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "VMM Communication Exception (#VC)",
    "Security Exception (#SX)",
    "Reserved"
};

void interrupts_init(void) {
    idt_init();

    for (uint32_t i = 0; i < ISR_STUB_COUNT; i++) {
        idt_set_gate((uint8_t)i, isr_stub_table[i]);
    }

    /* IRQs 0-15 are now vectors 32-47; all lines are left masked. */
    pic_remap();
}

void isr_handler(interrupt_frame_t *frame) {
    uint64_t vector = frame->vector;

    if (vector < ISR_EXCEPTION_COUNT) {
        const char *name = exception_names[vector];
        char reason[160];

        if (!name) {
            name = "Unknown CPU Exception";
        }

        (void)snprintf(reason, sizeof(reason),
                       "CPU Exception %lu: %s (error=0x%016lx, rip=0x%016lx)",
                       (unsigned long)vector, name,
                       (unsigned long)frame->error_code,
                       (unsigned long)frame->rip);

        kernel_panic(reason, __FILE__, (uint32_t)__LINE__);
    }

    if (vector < ISR_STUB_COUNT) {
        /* IRQ 0-15: acknowledge the PIC and return for now. */
        pic_send_eoi((uint8_t)(vector - ISR_EXCEPTION_COUNT));
        return;
    }

    kernel_panic("Unexpected interrupt vector", __FILE__, (uint32_t)__LINE__);
}
