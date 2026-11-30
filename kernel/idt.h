#ifndef JMCOS_IDT_H
#define JMCOS_IDT_H

#include <stdint.h>

struct interrupt_frame {
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
};

void idt_set_interrupt_gate(
    uint8_t vector, uintptr_t handler_address, uint16_t code_selector, uint8_t dpl
);

void idt_load(void);

#endif
