#include "shell.h"
#include "keyboard.h"

static bool string_equal(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

void shell_run(struct console *con, struct kernel_heap *heap) {
    size_t capacity = 64;
    char *line = kmalloc(heap, capacity);
    if (line == NULL) {
        return;
    }

    size_t len = 0;
    console_write(con, "jmcos> ");

    for (;;) {
        __asm__ volatile("cli" : : : "memory");

        char c;
        if (keyboard_read_char(&c)) {
            __asm__ volatile("sti" : : : "memory");

            if (c == '\b') {
                if (len > 0) {
                    --len;
                    console_putc(con, '\b');
                }
            } else if (c == '\n') {
                console_putc(con, '\n');
                line[len] = '\0';

                if (string_equal(line, "help")) {
                    console_write(
                        con,
                        "help     print this help message\n"
                        "clear    clear the console\n"
                    );
                } else if (string_equal(line, "clear")) {
                    console_clear(con);
                } else if (len > 0) {
                    console_write(
                        con,
                        "unknown command. "
                        "type 'help' for available commands\n"
                    );
                }

                len = 0;
                console_write(con, "jmcos> ");
            } else {
                if (len == capacity - 1) {
                    if (capacity >= 512) {
                        continue;
                    }
                    char *new_line = kmalloc(heap, capacity * 2);
                    if (new_line == NULL) {
                        continue;
                    }
                    for (size_t i = 0; i < len; ++i) {
                        new_line[i] = line[i];
                    }
                    line = new_line;
                    capacity *= 2;
                }
                line[len++] = c;
                console_putc(con, c);
            }
        } else {
            __asm__ volatile("sti\n\thlt" : : : "memory");
        }
    }
}
