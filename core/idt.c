#include "idt.h"

#define IDT_ENTRIES 256

#define KERNEL_CODE_SELECTOR 0x08
#define IDT_GATE_PRESENT      0x80
#define IDT_GATE_DPL0         0x00
#define IDT_GATE_INTERRUPT64  0x0E
#define IDT_INTERRUPT_GATE   (IDT_GATE_PRESENT | IDT_GATE_DPL0 | IDT_GATE_INTERRUPT64)

typedef struct {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t zero;
} __attribute__((packed)) idt_entry_t;

typedef struct {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed)) idt_ptr_t;

static idt_entry_t idt[IDT_ENTRIES];
static idt_ptr_t idtp;

void idt_set_gate(uint8_t vector, uint64_t handler) {
    idt[vector].offset_low = (uint16_t)(handler & 0xFFFFU);
    idt[vector].selector = KERNEL_CODE_SELECTOR;
    idt[vector].ist = 0;
    idt[vector].type_attr = IDT_INTERRUPT_GATE;
    idt[vector].offset_mid = (uint16_t)((handler >> 16) & 0xFFFFU);
    idt[vector].offset_high = (uint32_t)((handler >> 32) & 0xFFFFFFFFU);
    idt[vector].zero = 0;
}

void idt_init(void) {
    for (uint32_t i = 0; i < IDT_ENTRIES; i++) {
        idt[i].offset_low = 0;
        idt[i].selector = 0;
        idt[i].ist = 0;
        idt[i].type_attr = 0;
        idt[i].offset_mid = 0;
        idt[i].offset_high = 0;
        idt[i].zero = 0;
    }

    idtp.limit = (uint16_t)(sizeof(idt) - 1);
    idtp.base = (uint64_t)&idt[0];

    __asm__ volatile ("lidt %0" : : "m"(idtp));
}
