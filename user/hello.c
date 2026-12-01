#include "runtime/syscall.h"

int main(void) {
    static const char message[] = "Hello from user space!\n";
    const size_t length = sizeof(message) - 1;

    return write(1, message, length) == (long)length ? 0 : 1;
}
