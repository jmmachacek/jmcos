#ifndef JMCOS_IDT_H
#define JMCOS_IDT_H

#include <stdint.h>

void idt_set_interrupt_gate(
    uint8_t vector, uintptr_t handler_address, uint16_t code_selector, uint8_t dpl
);

void idt_load(void);

#endif
