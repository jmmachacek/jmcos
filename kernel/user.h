#ifndef JMCOS_USER_H
#define JMCOS_USER_H

#include <stddef.h>

#include "paging.h"

#define USER_CODE_BASE 0x400000ULL
#define USER_STACK_TOP 0x800000ULL

struct user_program {
    uint64_t pml4_physical;
    uint64_t entry;
    uint64_t stack_top;
};

bool user_program_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, const void *image,
    size_t image_size, struct user_program *out
);

uint64_t user_enter(const struct user_program *program);

_Noreturn void user_leave(uint64_t status);

#endif
