#ifndef JMCOS_CPU_H
#define JMCOS_CPU_H

#define CPU_CONTEXT_SIZE 160

#ifndef __ASSEMBLER__

#include <stdint.h>

struct cpu_context {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    uint64_t rip, cs, rflags, rsp, ss;
};

_Noreturn void cpu_halt(void);

#endif
#endif
