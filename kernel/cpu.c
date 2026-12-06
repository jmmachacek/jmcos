#include <stddef.h>

#include "cpu.h"

_Static_assert(offsetof(struct cpu_context, r15) == 0, "invalid r15 offset");
_Static_assert(offsetof(struct cpu_context, r14) == 8, "invalid r14 offset");
_Static_assert(offsetof(struct cpu_context, r13) == 16, "invalid r13 offset");
_Static_assert(offsetof(struct cpu_context, r12) == 24, "invalid r12 offset");
_Static_assert(offsetof(struct cpu_context, r11) == 32, "invalid r11 offset");
_Static_assert(offsetof(struct cpu_context, r10) == 40, "invalid r10 offset");
_Static_assert(offsetof(struct cpu_context, r9) == 48, "invalid r9 offset");
_Static_assert(offsetof(struct cpu_context, r8) == 56, "invalid r8 offset");
_Static_assert(offsetof(struct cpu_context, rdi) == 64, "invalid rdi offset");
_Static_assert(offsetof(struct cpu_context, rsi) == 72, "invalid rsi offset");
_Static_assert(offsetof(struct cpu_context, rbp) == 80, "invalid rbp offset");
_Static_assert(offsetof(struct cpu_context, rdx) == 88, "invalid rdx offset");
_Static_assert(offsetof(struct cpu_context, rcx) == 96, "invalid rcx offset");
_Static_assert(offsetof(struct cpu_context, rbx) == 104, "invalid rbx offset");
_Static_assert(offsetof(struct cpu_context, rax) == 112, "invalid rax offset");
_Static_assert(offsetof(struct cpu_context, rip) == 120, "invalid rip offset");
_Static_assert(offsetof(struct cpu_context, cs) == 128, "invalid cs offset");
_Static_assert(offsetof(struct cpu_context, rflags) == 136, "invalid rflags offset");
_Static_assert(offsetof(struct cpu_context, rsp) == 144, "invalid rsp offset");
_Static_assert(offsetof(struct cpu_context, ss) == 152, "invalid ss offset");
_Static_assert(sizeof(struct cpu_context) == CPU_CONTEXT_SIZE, "cpu_context must be 160 bytes");

_Noreturn void cpu_halt(void) {
    __asm__ volatile("cli" : : : "memory");
    for (;;) {
        __asm__ volatile("hlt");
    }
}
