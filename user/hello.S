#include <jmcos/syscall_numbers.h>

.section .text
.global _start
_start:
    movl $SYSCALL_WRITE, %eax
    leaq message(%rip), %rdi
    movl $(message_end - message), %esi
    int $SYSCALL_VECTOR

    movl $SYSCALL_EXIT, %eax
    xorl %edi, %edi
    int $SYSCALL_VECTOR
    ud2

message:
    .ascii "Hello from user space!\n"
message_end:

.section .note.GNU-stack,"",@progbits
