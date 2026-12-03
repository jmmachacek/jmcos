#include <sys/syscall.h>

.section .text
.global _start
_start:
    movl (%rsp), %edi  # argc
    leaq 8(%rsp), %rsi # argv
    call main
    movl %eax, %edi    # exit code
    movl $SYSCALL_EXIT, %eax
    int $SYSCALL_VECTOR
    ud2

.section .note.GNU-stack,"",@progbits
