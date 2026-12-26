#ifndef OPENSYDNEY_PIC_H
#define OPENSYDNEY_PIC_H

#include <stdint.h>

/* Remap the two 8259 PICs so IRQ 0-15 become vectors 32-47 and mask all IRQs. */
void pic_remap(void);

/* Send End-Of-Interrupt for the given IRQ line (0-15). */
void pic_send_eoi(uint8_t irq);

#endif
