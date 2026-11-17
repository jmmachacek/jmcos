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

static void debug_write(const char *str) {
    while (*str != '\0') {
        debug_putc(*str++);
    }
}

static void loop(void) {
    while (1) {
    }
}

void kernel_main(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        debug_write("!\n");
        loop();
    }

    debug_write("K\n");

    if (framebuffer_request.response == 0 ||
        framebuffer_request.response->framebuffer_count == 0) {
        debug_write("F\n");
        loop();
    }

    struct limine_framebuffer *fb =
        framebuffer_request.response->framebuffers[0];
    if (!(fb->memory_model == LIMINE_FRAMEBUFFER_RGB && fb->bpp == 32 &&
          fb->red_mask_size == 8 && fb->green_mask_size == 8 &&
          fb->blue_mask_size == 8 && fb->red_mask_shift <= 24 &&
          fb->green_mask_shift <= 24 && fb->blue_mask_shift <= 24 &&
          fb->pitch % sizeof(uint32_t) == 0)) {
        debug_write("P\n");
        loop();
    }

    struct console con = {
        .fb = fb,
        .fg_color = make_color(fb, 255, 255, 255),
        .bg_color = make_color(fb, 0, 0, 255),
    };
    console_clear(&con);
    for (uint64_t i = 0; i < fb->height / 8; ++i) {
        console_write(&con, "Line\n");
    }
    console_write(&con, "After scroll");

    debug_write("V\n");

    loop();
}
