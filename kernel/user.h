#ifndef JMCOS_USER_H
#define JMCOS_USER_H

#include <stddef.h>

#include "cpu.h"
#include "paging.h"

#define USER_STACK_TOP 0x800000ULL
#define USER_STACK_BASE (USER_STACK_TOP - PAGE_SIZE)

struct user_program {
    uint64_t pml4_physical;
    uint64_t entry;
    uint64_t stack_pointer;
};

bool user_program_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, const void *image,
    size_t image_size, size_t argc, const char *const argv[], struct user_program *out
);

void user_enter(uint64_t pml4_physical, const struct cpu_context *context);

_Noreturn void user_leave(void);

#endif
