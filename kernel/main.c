#include "console.h"
#include "graphics.h"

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

__attribute__((used, section(".limine_requests_end"), aligned(8)))
static volatile uint64_t end_marker[] = LIMINE_REQUESTS_END_MARKER;
// clang-format on

static void debug_putc(uint8_t byte) {
    __asm__ volatile("outb %0, $0xe9" : : "a"(byte));
}

static void debug_println(const char *str) {
    while (*str != '\0') {
        debug_putc(*str++);
    }
    debug_putc('\n');
}

static void loop(void) {
    while (1) {
    }
}

void kernel_main(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        debug_println("!");
        loop();
    }

    debug_println("K");

    if (framebuffer_request.response == 0 ||
        framebuffer_request.response->framebuffer_count == 0) {
        debug_println("F");
        loop();
    }

    struct limine_framebuffer *fb =
        framebuffer_request.response->framebuffers[0];
    if (!(fb->memory_model == LIMINE_FRAMEBUFFER_RGB && fb->bpp == 32 &&
          fb->red_mask_size == 8 && fb->green_mask_size == 8 &&
          fb->blue_mask_size == 8 && fb->red_mask_shift <= 24 &&
          fb->green_mask_shift <= 24 && fb->blue_mask_shift <= 24 &&
          fb->pitch % sizeof(uint32_t) == 0)) {
        debug_println("P");
        loop();
    }

    const char text[] = "Hello, world!";
    uint64_t width = 8 * (sizeof(text) - 1);
    fill_rect(fb, 0, 0, width, 8, make_color(fb, 0, 0, 255));
    draw_text8(fb, 0, 0, text, make_color(fb, 255, 255, 255));

    struct console con = {
        .fb = fb,
        .row = 1,
        .fg_color = make_color(fb, 255, 255, 255),
        .bg_color = make_color(fb, 0, 0, 255),
    };
    console_putc(&con, 'O');
    console_putc(&con, 'K');
    console_putc(&con, '\n');
    console_putc(&con, '!');

    debug_println("V");

    loop();
}
