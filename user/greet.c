#include "runtime/syscall.h"

char name[64];
size_t length = 0;

int main(void) {
    write(1, "Enter your name: ", sizeof("Enter your name: ") - 1);

    for (;;) {
        char c;
        if (read(0, &c, 1) != 1) {
            return 1;
        }

        if (c == '\n') {
            break;
        }
        if (c == '\b' && length > 0) {
            --length;
            write(1, "\b", 1);
        } else if (c >= 0x20 && c <= 0x7e && length < sizeof(name)) {
            name[length++] = c;
            write(1, &c, 1);
        }
    }

    write(1, "\nHello, ", sizeof("\nHello, ") - 1);
    write(1, name, length);
    write(1, "!\n", sizeof("!\n") - 1);
    return 0;
}
