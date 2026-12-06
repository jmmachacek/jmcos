.section .text
.macro interrupt_entry handler
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rbp
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    cld
    movq %rsp, %rdi
    call \handler
    jmp cpu_context_restore
.endm

.global syscall_entry
syscall_entry:
    interrupt_entry syscall_dispatch

.global pit_entry
pit_entry:
    interrupt_entry pit_on_irq

.section .note.GNU-stack,"",@progbits
