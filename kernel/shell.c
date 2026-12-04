#include <string.h>

#include "console.h"
#include "keyboard.h"
#include "pit.h"
#include "shell.h"
#include "syscall.h"
#include "user.h"

struct shell_context {
    struct console *con;
    const struct kernel_heap *heap;
};

struct shell_command {
    const char *name;
    const char *description;
    void (*run)(struct shell_context *ctx, char *args);
};

struct embedded_program {
    const char *name;
    const uint8_t *start;
    const uint8_t *end;
};

extern const uint8_t _binary_build_user_hello_elf_start[];
extern const uint8_t _binary_build_user_hello_elf_end[];

extern const uint8_t _binary_build_user_false_elf_start[];
extern const uint8_t _binary_build_user_false_elf_end[];

extern const uint8_t _binary_build_user_greet_elf_start[];
extern const uint8_t _binary_build_user_greet_elf_end[];

extern const uint8_t _binary_build_user_echo_elf_start[];
extern const uint8_t _binary_build_user_echo_elf_end[];

static const struct embedded_program programs[] = {
    {"hello", _binary_build_user_hello_elf_start, _binary_build_user_hello_elf_end},
    {"false", _binary_build_user_false_elf_start, _binary_build_user_false_elf_end},
    {"greet", _binary_build_user_greet_elf_start, _binary_build_user_greet_elf_end},
    {"echo", _binary_build_user_echo_elf_start, _binary_build_user_echo_elf_end},
};

static const size_t n_programs = sizeof(programs) / sizeof(programs[0]);

static void cmd_help(struct shell_context *ctx, char *args);
static void cmd_run(struct shell_context *ctx, char *args);
static void cmd_clear(struct shell_context *ctx, char *args);
static void cmd_echo(struct shell_context *ctx, char *args);
static void cmd_uptime(struct shell_context *ctx, char *args);
static void cmd_mem(struct shell_context *ctx, char *args);

static const struct shell_command commands[] = {
    {"help", "print this help message", cmd_help},
    {"run", "run a user program", cmd_run},
    {"clear", "clear the console", cmd_clear},
    {"echo", "print the given arguments", cmd_echo},
    {"uptime", "show time since kernel startup", cmd_uptime},
    {"mem", "show kernel heap usage", cmd_mem},
};

static const size_t n_commands = sizeof(commands) / sizeof(commands[0]);

static void cmd_help(struct shell_context *ctx, char *args) {
    (void)args;

    size_t max_name_len = 0;
    for (size_t i = 0; i < n_commands; ++i) {
        size_t name_len = strlen(commands[i].name);
        if (name_len > max_name_len) {
            max_name_len = name_len;
        }
    }

    size_t column_width = max_name_len + 4;
    char padding[column_width + 1];
    memset(padding, ' ', column_width);
    padding[column_width] = '\0';

    for (size_t i = 0; i < n_commands; ++i) {
        const struct shell_command *command = &commands[i];
        const char *spaces = padding + strlen(command->name);
        console_writef(ctx->con, "%s%s%s\n", command->name, spaces, command->description);
    }
}

static void cmd_run(struct shell_context *ctx, char *args) {
    const char *argv[64];
    size_t argc = 0;

    char *cur = args;
    while (*cur != '\0') {
        while (*cur == ' ') {
            ++cur;
        }
        if (*cur == '\0') {
            break;
        }

        if (argc == sizeof(argv) / sizeof(argv[0])) {
            console_write(ctx->con, "too many arguments\n");
            return;
        }

        argv[argc++] = cur;

        while (*cur != '\0' && *cur != ' ') {
            ++cur;
        }
        if (*cur == ' ') {
            *cur++ = '\0';
        }
    }

    if (argc == 0) {
        console_write(ctx->con, "usage: run <program> [args...]\n");
        return;
    }

    const struct embedded_program *embedded = NULL;
    for (size_t i = 0; i < n_programs; ++i) {
        if (strcmp(argv[0], programs[i].name) == 0) {
            embedded = &programs[i];
            break;
        }
    }
    if (embedded == NULL) {
        console_write(ctx->con, "unknown user program\n");
        return;
    }

    struct user_program program;
    size_t image_size = (uintptr_t)embedded->end - (uintptr_t)embedded->start;
    if (!user_program_create(
            ctx->heap->allocator, ctx->heap->pml4_physical, embedded->start, image_size, argc, argv,
            &program
        )) {
        console_write(ctx->con, "failed to load user program\n");
        return;
    }

    syscall_set_context(ctx->con, ctx->heap->allocator, &program);
    uint64_t status = user_enter(&program);
    syscall_set_context(NULL, NULL, NULL);
    address_space_destroy(ctx->heap->allocator, program.pml4_physical);

    console_writef(ctx->con, "user program exited with status %lu\n", status);
}

static void cmd_clear(struct shell_context *ctx, char *args) {
    (void)args;
    console_clear(ctx->con);
}

static void cmd_echo(struct shell_context *ctx, char *args) {
    console_writef(ctx->con, "%s\n", args);
}

static void cmd_uptime(struct shell_context *ctx, char *args) {
    (void)args;
    uint64_t seconds = pit_get_ticks() / PIT_TICKS_PER_SECOND;
    console_writef(ctx->con, "%lu s\n", seconds);
}

static void cmd_mem(struct shell_context *ctx, char *args) {
    (void)args;
    const struct kernel_heap *heap = ctx->heap;
    console_writef(
        ctx->con,
        "heap used      %lu\n"
        "heap mapped    %lu\n"
        "heap capacity  %lu\n",
        heap->next - heap->base, heap->mapped_end - heap->base, heap->limit - heap->base
    );
}

static void shell_run_command(struct shell_context *ctx, char *line) {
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
    if (*args == ' ') {
        *args++ = '\0';
        while (*args == ' ') {
            ++args;
        }
    }

    for (size_t i = 0; i < n_commands; ++i) {
        if (strcmp(name, commands[i].name) == 0) {
            commands[i].run(ctx, args);
            return;
        }
    }

    console_write(ctx->con, "unknown command. type 'help' for available commands\n");
}

void shell_run(struct console *con, struct kernel_heap *heap) {
    size_t capacity = 64;
    char *line = kmalloc(heap, capacity);
    if (line == NULL) {
        return;
    }

    struct shell_context ctx = {
        .con = con,
        .heap = heap,
    };
    size_t len = 0;
    size_t caret_back = 0;
    console_write(con, "jmcos> ");
    console_toggle_cursor(con, 0);

    for (;;) {
        __asm__ volatile("cli" : : : "memory");

        int key;
        if (keyboard_read_key(&key)) {
            __asm__ volatile("sti" : : : "memory");

            if (key == KEY_LEFT || key == KEY_RIGHT) {
                size_t next_back = caret_back;

                if (key == KEY_LEFT && caret_back < len) {
                    ++next_back;
                } else if (key == KEY_RIGHT && caret_back > 0) {
                    --next_back;
                } else {
                    continue;
                }

                console_toggle_cursor(con, caret_back);
                if (console_toggle_cursor(con, next_back)) {
                    caret_back = next_back;
                } else {
                    console_toggle_cursor(con, caret_back);
                }
                continue;
            }

            size_t pos = len - caret_back;
            if (key == '\b' || key == KEY_DELETE) {
                size_t erase_pos;
                if (key == '\b') {
                    if (pos == 0) {
                        continue;
                    }
                    erase_pos = pos - 1;
                } else {
                    if (pos == len) {
                        continue;
                    }
                    erase_pos = pos;
                }

                console_toggle_cursor(con, caret_back);
                for (size_t i = 0; i < len - erase_pos; ++i) {
                    console_putc(con, '\b');
                }

                size_t suffix_len = len - erase_pos - 1;
                memmove(line + erase_pos, line + erase_pos + 1, suffix_len);
                --len;
                caret_back = suffix_len;
                for (size_t i = erase_pos; i < len; ++i) {
                    console_putc(con, line[i]);
                }

                if (!console_toggle_cursor(con, caret_back)) {
                    caret_back = 0;
                    console_toggle_cursor(con, caret_back);
                }
            } else if (key == '\n') {
                console_toggle_cursor(con, caret_back);
                console_putc(con, '\n');
                line[len] = '\0';

                shell_run_command(&ctx, line);

                len = 0;
                console_write(con, "jmcos> ");
                caret_back = 0;
                console_toggle_cursor(con, caret_back);
            } else if (key >= ' ' && key <= '~') { // printable ASCII character
                if (len == capacity - 1) {
                    if (capacity >= 512) {
                        continue;
                    }

                    char *new_line = kmalloc(heap, capacity * 2);
                    if (new_line == NULL) {
                        continue;
                    }

                    memcpy(new_line, line, len);
                    line = new_line;
                    capacity *= 2;
                }

                console_toggle_cursor(con, caret_back);
                for (size_t i = 0; i < caret_back; ++i) {
                    console_putc(con, '\b');
                }

                memmove(line + pos + 1, line + pos, caret_back);
                line[pos] = (char)key;
                ++len;
                for (size_t i = pos; i < len; ++i) {
                    console_putc(con, line[i]);
                }

                if (!console_toggle_cursor(con, caret_back)) {
                    caret_back = 0;
                    console_toggle_cursor(con, caret_back);
                }
            }
        } else {
            __asm__ volatile("sti\n\thlt" : : : "memory");
        }
    }
}
