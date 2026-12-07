#ifndef JMCOS_SYSCALL_H
#define JMCOS_SYSCALL_H

#include "console.h"
#include "cpu.h"
#include "paging.h"

void syscall_entry(void);

void syscall_init(struct console *con, const struct page_allocator *allocator);

void syscall_dispatch(struct cpu_context *frame);

void syscall_wake_input(void);

#endif
