#ifndef JMCOS_PROCESS_H
#define JMCOS_PROCESS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cpu.h"
#include "paging.h"
#include "user.h"

enum process_state {
    PROCESS_UNUSED = 0,
    PROCESS_RUNNABLE,
    PROCESS_RUNNING,
    PROCESS_ZOMBIE,
};

struct process {
    uint64_t pid;
    enum process_state state;
    struct user_program program;
    uint64_t exit_status;
    struct cpu_context context;
};

struct process *process_current(void);

struct process *process_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, const void *image,
    size_t image_size, size_t argc, const char *const argv[]
);

void process_run(struct process *process);

bool process_schedule(void);

_Noreturn void process_exit(uint64_t status);

_Noreturn void process_yield(const struct cpu_context *context);

void process_destroy(struct page_allocator *allocator, struct process *process);

#endif
