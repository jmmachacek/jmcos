#include <stddef.h>

#include "console.h"
#include "graphics.h"
#include "heap.h"
#include "idt.h"
#include "keyboard.h"
#include "pic.h"
#include "pit.h"

#include "limine.h"

// clang-format off
__attribute__((used, section(".limine_requests_start"), aligned(8)))
static volatile uint64_t start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile uint64_t base_revision[] = LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0,
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0,
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0,
};

__attribute__((used, section(".limine_requests_end"), aligned(8)))
static volatile uint64_t end_marker[] = LIMINE_REQUESTS_END_MARKER;
// clang-format on

static void debug_putc(uint8_t byte) {
    __asm__ volatile("outb %0, $0xe9" : : "a"(byte));
}

static void debug_write(const char *str) {
    while (*str != '\0') {
        debug_putc(*str++);
    }
}

void debug_write_hex64(uint64_t value) {
    debug_putc('0');
    debug_putc('x');

    static const char digits[20] = "0123456789abcdef";
    for (uint64_t shift = 64; shift > 0; shift -= 4) {
        debug_putc(digits[(value >> (shift - 4)) & 0xfULL]);
    }
}

static void loop(void) {
    for (;;) {
    }
}

struct interrupt_frame {
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
};

static __attribute__((interrupt)) void invalid_opcode_handler(struct interrupt_frame *frame) {
    debug_write("invalid opcode:\n  rip: ");
    debug_write_hex64(frame->rip);
    debug_putc('\n');

    loop();
}

static __attribute__((interrupt)) void general_protection_handler(
    struct interrupt_frame *frame, uint64_t error_code
) {
    debug_write("general protection fault:\n  error code: ");
    debug_write_hex64(error_code);
    debug_write("\n  rip: ");
    debug_write_hex64(frame->rip);
    debug_putc('\n');

    loop();
}

static __attribute__((interrupt)) void page_fault_handler(
    struct interrupt_frame *frame, uint64_t error_code
) {
    uint64_t cr2;
    __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));

    debug_write("page fault:\n  cr2: ");
    debug_write_hex64(cr2);
    debug_write("\n  error code: ");
    debug_write_hex64(error_code);
    debug_write("\n  rip: ");
    debug_write_hex64(frame->rip);
    debug_putc('\n');

    loop();
}

static volatile uint64_t timer_ticks;

static __attribute__((interrupt)) void timer_handler(struct interrupt_frame *frame) {
    (void)frame;
    ++timer_ticks;
    pic_eoi_master();
}

static __attribute__((interrupt)) void keyboard_handler(struct interrupt_frame *frame) {
    (void)frame;
    keyboard_on_irq();
    pic_eoi_master();
}

static bool string_equal(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

void kernel_main(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        debug_write("fatal: base revision not supported by bootloader\n");
        loop();
    }

    uint64_t code_selector;
    __asm__ volatile("mov %%cs, %0" : "=r"(code_selector));
    idt_set_interrupt_gate(6, (uintptr_t)invalid_opcode_handler, code_selector);
    idt_set_interrupt_gate(13, (uintptr_t)general_protection_handler, code_selector);
    idt_set_interrupt_gate(14, (uintptr_t)page_fault_handler, code_selector);
    idt_set_interrupt_gate(0x20, (uintptr_t)timer_handler, code_selector);
    idt_set_interrupt_gate(0x21, (uintptr_t)keyboard_handler, code_selector);
    idt_load();

    pic_init();
    pit_init();
    pic_use_legacy_routing();
    pic_set_master_mask(0xFC); // allow IRQ0 and IRQ1 through the PIC
    __asm__ volatile("sti" : : : "memory");

    if (framebuffer_request.response == NULL ||
        framebuffer_request.response->framebuffer_count == 0) {
        debug_write("fatal: framebuffer request failed\n");
        loop();
    }

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];
    if (!(fb->memory_model == LIMINE_FRAMEBUFFER_RGB && fb->bpp == 32 && fb->red_mask_size == 8 &&
            fb->green_mask_size == 8 && fb->blue_mask_size == 8 && fb->red_mask_shift <= 24 &&
            fb->green_mask_shift <= 24 && fb->blue_mask_shift <= 24 &&
            fb->pitch % sizeof(uint32_t) == 0)) {
        debug_write("fatal: framebuffer is not valid\n");
        loop();
    }

    debug_write("success: framebuffer initialized; switching to console output\n");

    struct console con = {
        .fb = fb,
        .fg_color = make_color(fb, 230, 237, 243),
        .bg_color = make_color(fb, 20, 24, 32),
        .scale = 1,
    };

    console_clear(&con);

    if (memmap_request.response == NULL || memmap_request.response->entry_count == 0) {
        console_write(&con, "fatal: memmap request failed\n");
        loop();
    }

    if (hhdm_request.response == NULL) {
        console_write(&con, "fatal: hhdm request failed\n");
        loop();
    }

    struct page_allocator allocator = {
        .memmap = memmap_request.response,
        .hhdm_offset = hhdm_request.response->offset,
    };

    struct kernel_heap heap;
    uint64_t pml4_physical;
    __asm__ volatile("mov %%cr3, %0" : "=r"(pml4_physical));
    pml4_physical &= 0x000ffffffffff000ULL;
    if (!heap_init(&heap, &allocator, pml4_physical)) {
        console_write(&con, "fatal: failed to initialize kernel heap\n");
        loop();
    }

    size_t capacity = 64;
    char *line = kmalloc(&heap, capacity);
    if (line == NULL) {
        console_write(&con, "fatal: failed to allocate memory for shell input buffer\n");
        loop();
    }

    size_t len = 0;
    console_write(&con, "jmcos> ");

    for (;;) {
        __asm__ volatile("cli" : : : "memory");

        char c;
        if (keyboard_read_char(&c)) {
            __asm__ volatile("sti" : : : "memory");

            if (c == '\b') {
                if (len > 0) {
                    --len;
                    console_putc(&con, '\b');
                }
            } else if (c == '\n') {
                console_putc(&con, '\n');
                line[len] = '\0';

                if (string_equal(line, "help")) {
                    console_write(
                        &con,
                        "help     print this help message\n"
                        "clear    clear the console\n"
                    );
                } else if (string_equal(line, "clear")) {
                    console_clear(&con);
                } else if (len > 0) {
                    console_write(
                        &con,
                        "unknown command. "
                        "type 'help' for available commands\n"
                    );
                }

                len = 0;
                console_write(&con, "jmcos> ");
            } else {
                if (len == capacity - 1) {
                    if (capacity >= 512) {
                        continue;
                    }
                    char *new_line = kmalloc(&heap, capacity * 2);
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
                console_putc(&con, c);
            }
        } else {
            __asm__ volatile("sti\n\thlt" : : : "memory");
        }
    }
}
