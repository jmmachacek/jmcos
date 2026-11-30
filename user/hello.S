#include <jmcos/syscall_numbers.h>

.section .text
.global _start
_start:
    movl $SYSCALL_WRITE, %eax
    leaq message(%rip), %rdi
    movl $(message_end - message), %esi
    int $0x80

    movl $SYSCALL_EXIT, %eax
    xorl %edi, %edi
    int $0x80
    ud2

message:
    .ascii "Hello from user space!\n"
message_end:

.section .note.GNU-stack,"",@progbits
