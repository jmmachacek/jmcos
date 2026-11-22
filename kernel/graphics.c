#include "graphics.h"

uint32_t make_color(const struct limine_framebuffer *fb, uint8_t red, uint8_t green, uint8_t blue) {
    return ((uint32_t)red << fb->red_mask_shift) | ((uint32_t)green << fb->green_mask_shift) |
           ((uint32_t)blue << fb->blue_mask_shift);
}

static void put_pixel(const struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint32_t color) {
    volatile uint32_t *pixels = fb->address;
    uint64_t stride = fb->pitch / sizeof(uint32_t);
    uint64_t i = y * stride + x;
    pixels[i] = color;
}

void fill_rect(
    const struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint64_t width, uint64_t height,
    uint32_t color
) {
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

void xor_rect(
    const struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint64_t width, uint64_t height,
    uint32_t mask
) {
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

    volatile uint32_t *pixels = fb->address;
    uint64_t stride = fb->pitch / sizeof(uint32_t);
    for (uint64_t py = y; py < y + height; ++py) {
        for (uint64_t px = x; px < x + width; ++px) {
            pixels[py * stride + px] ^= mask;
        }
    }
}

void draw_glyph(
    const struct limine_framebuffer *fb, uint64_t x, uint64_t y, const uint16_t glyph[FONT_HEIGHT],
    uint32_t color, uint16_t scale
) {
    uint64_t cell_width = FONT_WIDTH * scale;
    uint64_t width = fb->width - x;
    if (width > cell_width) {
        width = cell_width;
    }
    uint64_t cell_height = FONT_HEIGHT * scale;
    uint64_t height = fb->height - y;
    if (height > cell_height) {
        height = cell_height;
    }

    for (uint64_t dy = 0; dy < height; ++dy) {
        uint16_t row = glyph[dy / scale];
        for (uint64_t dx = 0; dx < width; ++dx) {
            if (row & (1u << (FONT_WIDTH - 1 - dx / scale))) {
                put_pixel(fb, x + dx, y + dy, color);
            }
        }
    }
}

void scroll_up(const struct limine_framebuffer *fb, uint64_t delta, uint32_t bg_color) {
    if (delta == 0) {
        return;
    }
    if (delta >= fb->height) {
        fill_rect(fb, 0, 0, fb->width, fb->height, bg_color);
        return;
    }

    volatile uint32_t *pixels = fb->address;
    uint64_t stride = fb->pitch / sizeof(uint32_t);
    for (uint64_t y = 0; y < fb->height - delta; ++y) {
        for (uint64_t x = 0; x < fb->width; ++x) {
            pixels[y * stride + x] = pixels[(y + delta) * stride + x];
        }
    }
    fill_rect(fb, 0, fb->height - delta, fb->width, delta, bg_color);
}
