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

static const uint8_t glyph_A[8] = {
    0x3c, 0x42, 0x42, 0x7e, 0x42, 0x42, 0x42, 0x00,
};
static const uint8_t glyph_B[8] = {
    0x7c, 0x42, 0x42, 0x7c, 0x42, 0x42, 0x7c, 0x00,
};
static const uint8_t glyph_C[8] = {
    0x3c, 0x42, 0x40, 0x40, 0x40, 0x42, 0x3c, 0x00,
};
static const uint8_t glyph_D[8] = {
    0x78, 0x44, 0x42, 0x42, 0x42, 0x44, 0x78, 0x00,
};
static const uint8_t glyph_E[8] = {
    0x7e, 0x40, 0x40, 0x7c, 0x40, 0x40, 0x7e, 0x00,
};
static const uint8_t glyph_F[8] = {
    0x7e, 0x40, 0x40, 0x7c, 0x40, 0x40, 0x40, 0x00,
};
static const uint8_t glyph_G[8] = {
    0x3c, 0x42, 0x40, 0x4e, 0x42, 0x42, 0x3c, 0x00,
};
static const uint8_t glyph_H[8] = {
    0x42, 0x42, 0x42, 0x7e, 0x42, 0x42, 0x42, 0x00,
};
static const uint8_t glyph_I[8] = {
    0x7c, 0x10, 0x10, 0x10, 0x10, 0x10, 0x7c, 0x00,
};
static const uint8_t glyph_J[8] = {
    0x0e, 0x02, 0x02, 0x02, 0x02, 0x42, 0x3c, 0x00,
};
static const uint8_t glyph_K[8] = {
    0x42, 0x44, 0x48, 0x70, 0x48, 0x44, 0x42, 0x00,
};
static const uint8_t glyph_L[8] = {
    0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x7e, 0x00,
};
static const uint8_t glyph_M[8] = {
    0x42, 0x66, 0x5a, 0x5a, 0x42, 0x42, 0x42, 0x00,
};
static const uint8_t glyph_N[8] = {
    0x42, 0x62, 0x52, 0x4a, 0x46, 0x42, 0x42, 0x00,
};
static const uint8_t glyph_O[8] = {
    0x3c, 0x42, 0x42, 0x42, 0x42, 0x42, 0x3c, 0x00,
};
static const uint8_t glyph_P[8] = {
    0x7c, 0x42, 0x42, 0x7c, 0x40, 0x40, 0x40, 0x00,
};
static const uint8_t glyph_Q[8] = {
    0x3c, 0x42, 0x42, 0x42, 0x4a, 0x44, 0x3a, 0x00,
};
static const uint8_t glyph_R[8] = {
    0x7c, 0x42, 0x42, 0x7c, 0x48, 0x44, 0x42, 0x00,
};
static const uint8_t glyph_S[8] = {
    0x3c, 0x42, 0x40, 0x3c, 0x02, 0x42, 0x3c, 0x00,
};
static const uint8_t glyph_T[8] = {
    0x7c, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x00,
};
static const uint8_t glyph_U[8] = {
    0x42, 0x42, 0x42, 0x42, 0x42, 0x42, 0x3c, 0x00,
};
static const uint8_t glyph_V[8] = {
    0x42, 0x42, 0x42, 0x42, 0x24, 0x24, 0x18, 0x00,
};
static const uint8_t glyph_W[8] = {
    0x42, 0x42, 0x42, 0x5a, 0x5a, 0x5a, 0x24, 0x00,
};
static const uint8_t glyph_X[8] = {
    0x42, 0x42, 0x24, 0x18, 0x24, 0x42, 0x42, 0x00,
};
static const uint8_t glyph_Y[8] = {
    0x42, 0x42, 0x24, 0x18, 0x10, 0x10, 0x10, 0x00,
};
static const uint8_t glyph_Z[8] = {
    0x7e, 0x02, 0x04, 0x08, 0x10, 0x20, 0x7e, 0x00,
};
static const uint8_t glyph_space[8] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t glyph_exclamation[8] = {
    0x10, 0x10, 0x10, 0x10, 0x10, 0x00, 0x10, 0x00,
};
static const uint8_t glyph_period[8] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
};
static const uint8_t glyph_comma[8] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x10, 0x20,
};
static const uint8_t glyph_question[8] = {
    0x3c, 0x42, 0x02, 0x0c, 0x10, 0x00, 0x10, 0x00,
};

static const uint8_t *glyph_for(char c) {
    switch (c) {
    case 'A':
        return glyph_A;
    case 'B':
        return glyph_B;
    case 'C':
        return glyph_C;
    case 'D':
        return glyph_D;
    case 'E':
        return glyph_E;
    case 'F':
        return glyph_F;
    case 'G':
        return glyph_G;
    case 'H':
        return glyph_H;
    case 'I':
        return glyph_I;
    case 'J':
        return glyph_J;
    case 'K':
        return glyph_K;
    case 'L':
        return glyph_L;
    case 'M':
        return glyph_M;
    case 'N':
        return glyph_N;
    case 'O':
        return glyph_O;
    case 'P':
        return glyph_P;
    case 'Q':
        return glyph_Q;
    case 'R':
        return glyph_R;
    case 'S':
        return glyph_S;
    case 'T':
        return glyph_T;
    case 'U':
        return glyph_U;
    case 'V':
        return glyph_V;
    case 'W':
        return glyph_W;
    case 'X':
        return glyph_X;
    case 'Y':
        return glyph_Y;
    case 'Z':
        return glyph_Z;
    case ' ':
        return glyph_space;
    case '!':
        return glyph_exclamation;
    case '.':
        return glyph_period;
    case ',':
        return glyph_comma;
    default:
        return glyph_question;
    }
}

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

static void draw_text8(const struct limine_framebuffer *fb, uint64_t x,
                       uint64_t y, const char *text, uint32_t color) {
    while (*text != '\0') {
        draw_glyph8(fb, x, y, glyph_for(*text++), color);
        if (fb->width - x <= 8) {
            break;
        }
        x += 8;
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

    const char text[] = "HELLO, WORLD!";
    uint64_t width = 8 * (sizeof(text) - 1);
    fill_rect(fb, 0, 0, width, 8, make_color(fb, 0, 0, 255));
    draw_text8(fb, 0, 0, text, make_color(fb, 255, 255, 255));

    debug_println("V");

    loop();
}
