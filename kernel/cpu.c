#include "cpu.h"

_Noreturn void cpu_halt(void) {
    __asm__ volatile("cli" : : : "memory");
    for (;;) {
        __asm__ volatile("hlt");
    }
}
