#include <string.h>

#include "console.h"
#include "keyboard.h"
#include "pit.h"
#include "shell.h"

struct shell_context {
    struct console *con;
    const struct kernel_heap *heap;
};

struct shell_command {
    const char *name;
    const char *description;
    void (*run)(struct shell_context *ctx, const char *args);
};

static void cmd_help(struct shell_context *ctx, const char *args);
static void cmd_clear(struct shell_context *ctx, const char *args);
static void cmd_echo(struct shell_context *ctx, const char *args);
static void cmd_uptime(struct shell_context *ctx, const char *args);
static void cmd_mem(struct shell_context *ctx, const char *args);

static const struct shell_command commands[] = {
    {"help", "print this help message", cmd_help},
    {"clear", "clear the console", cmd_clear},
    {"echo", "print the given arguments", cmd_echo},
    {"uptime", "show time since kernel startup", cmd_uptime},
    {"mem", "show kernel heap usage", cmd_mem},
};

static void cmd_help(struct shell_context *ctx, const char *args) {
    (void)args;
    size_t n_commands = sizeof(commands) / sizeof(commands[0]);

    size_t max_name_len = 0;
    for (size_t i = 0; i < n_commands; ++i) {
        size_t name_len = strlen(commands[i].name);
        if (name_len > max_name_len) {
            max_name_len = name_len;
        }
    }

    for (size_t i = 0; i < n_commands; ++i) {
        console_write(ctx->con, commands[i].name);

        size_t name_len = strlen(commands[i].name);
        while (name_len < max_name_len + 4) {
            console_putc(ctx->con, ' ');
            ++name_len;
        }

        console_write(ctx->con, commands[i].description);
        console_putc(ctx->con, '\n');
    }
}

static void cmd_clear(struct shell_context *ctx, const char *args) {
    (void)args;
    console_clear(ctx->con);
}

static void cmd_echo(struct shell_context *ctx, const char *args) {
    (void)args;
    console_write(ctx->con, args);
    console_putc(ctx->con, '\n');
}

static void cmd_uptime(struct shell_context *ctx, const char *args) {
    (void)args;
    uint64_t seconds = pit_get_ticks() / PIT_TICKS_PER_SECOND;
    console_write_u64(ctx->con, seconds);
    console_write(ctx->con, " s\n");
}

static void cmd_mem(struct shell_context *ctx, const char *args) {
    (void)args;
    console_write(ctx->con, "heap used      ");
    console_write_u64(ctx->con, ctx->heap->next - ctx->heap->base);
    console_write(ctx->con, "\nheap mapped    ");
    console_write_u64(ctx->con, ctx->heap->mapped_end - ctx->heap->base);
    console_write(ctx->con, "\nheap capacity  ");
    console_write_u64(ctx->con, ctx->heap->limit - ctx->heap->base);
    console_putc(ctx->con, '\n');
}

static void shell_run_command(struct shell_context *ctx, char *line) {
    char *name = line;
    while (*name != '\0' && *name == ' ') {
        ++name;
    }
    if (*name == '\0') {
        return;
    }

    char *separator = strchr(name, ' ');
    const char *args = "";
    if (separator != NULL) {
        *separator = '\0';
        args = separator + 1;
        while (*args == ' ') {
            ++args;
        }
    }

    size_t n_commands = sizeof(commands) / sizeof(commands[0]);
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
    console_write(con, "jmcos> ");
    console_toggle_cursor(con);

    for (;;) {
        __asm__ volatile("cli" : : : "memory");

        char c;
        if (keyboard_read_char(&c)) {
            __asm__ volatile("sti" : : : "memory");

            if (c == '\b') {
                if (len > 0) {
                    console_toggle_cursor(con);
                    --len;
                    console_putc(con, '\b');
                    console_toggle_cursor(con);
                }
            } else if (c == '\n') {
                console_toggle_cursor(con);
                console_putc(con, '\n');
                line[len] = '\0';

                shell_run_command(&ctx, line);

                len = 0;
                console_write(con, "jmcos> ");
                console_toggle_cursor(con);
            } else {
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
                console_toggle_cursor(con);
                line[len++] = c;
                console_putc(con, c);
                console_toggle_cursor(con);
            }
        } else {
            __asm__ volatile("sti\n\thlt" : : : "memory");
        }
    }
}
