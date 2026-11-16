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

static uint32_t make_color(const struct limine_framebuffer *fb, uint8_t red,
                           uint8_t green, uint8_t blue) {
    return ((uint32_t)red << fb->red_mask_shift) |
           ((uint32_t)green << fb->green_mask_shift) |
           ((uint32_t)blue << fb->blue_mask_shift);
}

static void put_pixel(const struct limine_framebuffer *fb, uint64_t x,
                      uint64_t y, uint32_t color) {
    volatile uint32_t *pixels = fb->address;
    uint64_t stride = fb->pitch / sizeof(uint32_t);
    uint64_t i = y * stride + x;
    pixels[i] = color;
}

static void fill_rect(const struct limine_framebuffer *fb, uint64_t x,
                      uint64_t y, uint64_t width, uint64_t height,
                      uint32_t color) {
    if (width == 0 || height == 0) {
        return;
    }

    uint64_t visible_width = fb->width - x;
    if (visible_width < width) {
        width = visible_width;
    }
    uint64_t visible_height = fb->height - y;
    if (visible_height < height) {
        height = visible_height;
    }

    for (uint64_t py = y; py < y + height; ++py) {
        for (uint64_t px = x; px < x + width; ++px) {
            put_pixel(fb, px, py, color);
        }
    }
}

static const uint8_t glyph_F[8] = {0x7e, 0x40, 0x40, 0x7c,
                                   0x40, 0x40, 0x40, 0x00};

static void draw_glyph8(const struct limine_framebuffer *fb, uint64_t x,
                        uint64_t y, const uint8_t glyph[8], uint32_t color) {
    uint64_t width = fb->width - x;
    if (width > 8) {
        width = 8;
    }
    uint64_t height = fb->height - y;
    if (height > 8) {
        height = 8;
    }

    for (uint64_t dy = 0; dy < height; ++dy) {
        uint8_t row = glyph[dy];
        uint8_t mask = 0x80;
        for (uint64_t dx = 0; dx < width; ++dx) {
            if (row & mask) {
                put_pixel(fb, x + dx, y + dy, color);
            }
            mask >>= 1;
        }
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

    fill_rect(fb, 0, 0, 8, 8, make_color(fb, 0, 0, 255));
    draw_glyph8(fb, 0, 0, glyph_F, make_color(fb, 255, 255, 255));

    debug_println("V");

    loop();
}
