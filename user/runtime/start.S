#include <jmcos/syscall_numbers.h>

.section .text
.global _start
_start:
    call main
    movl %eax, %edi
    movl $SYSCALL_EXIT, %eax
    int $SYSCALL_VECTOR
    ud2

.section .note.GNU-stack,"",@progbits
