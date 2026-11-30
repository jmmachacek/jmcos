#include <stdint.h>

#include "gdt.h"

static uint64_t gdt[7] = {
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

_Static_assert(sizeof(struct gdtr) == 10, "gdtr must be 10 bytes");

struct __attribute__((packed)) tss {
    uint32_t reserved0;
    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved1;
    uint64_t ist[7];
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iomap_base;
};

_Static_assert(sizeof(struct tss) == 104, "tss must be 104 bytes");

static struct tss tss;

_Alignas(16) static uint8_t kernel_entry_stack[16 * 1024];

void gdt_init(void) {
    tss.rsp0 = (uintptr_t)(kernel_entry_stack + sizeof(kernel_entry_stack));
    tss.iomap_base = sizeof(tss);

    uint64_t base = (uintptr_t)&tss;
    uint64_t limit = sizeof(tss) - 1;

    gdt[5] = (limit & 0xffffULL) | ((base & 0xffffffULL) << 16) | (0x89ULL << 40) |
             (((limit >> 16) & 0xfULL) << 48) | (((base >> 24) & 0xffULL) << 56);
    gdt[6] = base >> 32;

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

    __asm__ volatile("ltr %0" : : "r"((uint16_t)0x28) : "memory");
}
