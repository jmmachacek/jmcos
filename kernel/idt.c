#include "idt.h"

struct __attribute__((packed)) idt_gate {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
};

_Static_assert(sizeof(struct idt_gate) == 16, "idt_gate must be 16 bytes");

static struct idt_gate idt[256];

void idt_set_interrupt_gate(
    uint8_t vector, uintptr_t handler_address, uint16_t code_selector, uint8_t dpl
) {
    idt[vector].offset_low = (uint16_t)handler_address;
    idt[vector].selector = code_selector;
    idt[vector].ist = 0;
    idt[vector].type_attr = 0x8e | ((dpl & 3u) << 5);
    idt[vector].offset_mid = (uint16_t)(handler_address >> 16);
    idt[vector].offset_high = (uint32_t)(handler_address >> 32);
    idt[vector].reserved = 0;
}

struct __attribute__((packed)) idtr {
    uint16_t limit;
    uint64_t base;
};

_Static_assert(sizeof(struct idtr) == 10, "idtr must be 10 bytes");

void idt_load(void) {
    const struct idtr descriptor = {
        .limit = sizeof(idt) - 1,
        .base = (uintptr_t)idt,
    };
    __asm__ volatile("lidt %0" : : "m"(descriptor) : "memory");
}
