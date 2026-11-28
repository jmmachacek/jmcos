#include <stdint.h>

static uint64_t gdt[] = {
    0x0000000000000000ULL, // null
    0x00af9a000000ffffULL, // kernel code
    0x00cf92000000ffffULL, // kernel data
    0x00cff2000000ffffULL, // user data
    0x00affa000000ffffULL, // user code
};

struct __attribute__((packed)) gdtr {
    uint16_t limit;
    uint64_t base;
};

void gdt_init(void) {
    const struct gdtr descriptor = {
        .limit = sizeof(gdt) - 1,
        .base = (uintptr_t)gdt,
    };
    __asm__ volatile(
        "lgdt %0\n\t"
        "pushq $0x08\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "1:\n\t"
        "movw $0x10, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%ss"
        :
        : "m"(descriptor)
        : "rax", "memory"
    );
}
