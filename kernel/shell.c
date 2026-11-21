#include "shell.h"
#include "keyboard.h"
#include "pit.h"

struct shell_command {
    const char *name;
    const char *description;
    void (*run)(struct console *con, const char *args);
};

void cmd_help(struct console *con, const char *args);
void cmd_clear(struct console *con, const char *args);
void cmd_echo(struct console *con, const char *args);
void cmd_uptime(struct console *con, const char *args);

static const struct shell_command commands[] = {
    {"help", "print this help message", cmd_help},
    {"clear", "clear the console", cmd_clear},
    {"echo", "print the given arguments", cmd_echo},
    {"uptime", "show time since kernel startup", cmd_uptime},
};

void cmd_help(struct console *con, const char *args) {
    (void)args;
    size_t n_commands = sizeof(commands) / sizeof(commands[0]);

    size_t max_name_len = 0;
    for (size_t i = 0; i < n_commands; ++i) {
        size_t name_len = 0;
        while (commands[i].name[name_len] != '\0') {
            ++name_len;
        }
        if (name_len > max_name_len) {
            max_name_len = name_len;
        }
    }

    for (size_t i = 0; i < n_commands; ++i) {
        size_t name_len = 0;
        while (commands[i].name[name_len] != '\0') {
            console_putc(con, commands[i].name[name_len]);
            ++name_len;
        }
        while (name_len < max_name_len + 4) {
            console_putc(con, ' ');
            ++name_len;
        }

        console_write(con, commands[i].description);
        console_putc(con, '\n');
    }
}

void cmd_clear(struct console *con, const char *args) {
    (void)args;
    console_clear(con);
}

void cmd_echo(struct console *con, const char *args) {
    (void)args;
    console_write(con, args);
    console_putc(con, '\n');
}

void cmd_uptime(struct console *con, const char *args) {
    (void)args;
    uint64_t seconds = pit_get_ticks() / PIT_TICKS_PER_SECOND;
    console_write_u64(con, seconds);
    console_write(con, " s\n");
}

static bool string_equal(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

static void shell_run_command(struct console *con, char *line) {
    char *name = line;
    while (*name != '\0' && *name == ' ') {
        ++name;
    }
    if (*name == '\0') {
        return;
    }

    char *args = name;
    while (*args != '\0' && *args != ' ') {
        ++args;
    }
    while (*args == ' ') {
        *args = '\0';
        ++args;
    }

    size_t n_commands = sizeof(commands) / sizeof(commands[0]);
    for (size_t i = 0; i < n_commands; ++i) {
        if (string_equal(name, commands[i].name)) {
            commands[i].run(con, args);
            return;
        }
    }

    console_write(con, "unknown command. type 'help' for available commands\n");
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

                shell_run_command(con, line);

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
