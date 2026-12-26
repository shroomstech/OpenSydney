#ifndef OPENSYDNEY_IDT_H
#define OPENSYDNEY_IDT_H

#include <stdint.h>

/* Clear the IDT, zero all gates, and load it with lidt. */
void idt_init(void);

/* Install a 64-bit kernel interrupt gate for the given vector. */
void idt_set_gate(uint8_t vector, uint64_t handler);

#endif
