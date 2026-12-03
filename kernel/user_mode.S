.section .bss
.p2align 3
saved_kernel_rsp:
    .quad 0

.section .text
.global user_enter
user_enter:
    movq 8(%rdi), %rsi  # entry
    movq 16(%rdi), %rdx # stack_pointer
    movq (%rdi), %rdi   # pml4_physical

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

    pushq $0x1b
    pushq %rdx
    pushq $0x202
    pushq $0x23
    pushq %rsi

    xorl %eax, %eax
    xorl %ebx, %ebx
    xorl %ecx, %ecx
    xorl %edx, %edx
    xorl %esi, %esi
    xorl %edi, %edi
    xorl %ebp, %ebp
    xorl %r8d, %r8d
    xorl %r9d, %r9d
    xorl %r10d, %r10d
    xorl %r11d, %r11d
    xorl %r12d, %r12d
    xorl %r13d, %r13d
    xorl %r14d, %r14d
    xorl %r15d, %r15d
    iretq

.global user_leave
user_leave:
    cli
    movq %rdi, %rax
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
