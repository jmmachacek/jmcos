#include "cpu.h"

.section .bss
.p2align 3
saved_kernel_rsp:
    .quad 0

.section .text
.global user_enter
user_enter:
    pushfq
    cli
    pushq %rbp
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    movq %cr3, %rax
    pushq %rax
    movq %rsp, saved_kernel_rsp(%rip)
    movq %rdi, %cr3

    subq $CPU_CONTEXT_SIZE, %rsp
    movq %rsp, %rdi
    movl $(CPU_CONTEXT_SIZE >> 3), %ecx
    cld
    rep movsq

.global user_context_restore
user_context_restore:
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rdi
    popq %rsi
    popq %rbp
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    iretq

.global user_leave
user_leave:
    cli
    movq saved_kernel_rsp(%rip), %rsp
    popq %rcx
    movq %rcx, %cr3

    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbx
    popq %rbp
    popfq
    retq

.section .note.GNU-stack,"",@progbits
