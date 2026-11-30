#include <jmcos/syscall_numbers.h>

.section .text
.global _start
_start:
    movl $SYSCALL_EXIT, %eax
    movl $1, %edi
    int $SYSCALL_VECTOR
    ud2

.section .note.GNU-stack,"",@progbits
