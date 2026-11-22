#ifndef JMCOS_GRAPHICS_H
#define JMCOS_GRAPHICS_H

#include "font.h"
#include "limine.h"

uint32_t make_color(const struct limine_framebuffer *fb, uint8_t red, uint8_t green, uint8_t blue);

void fill_rect(
    const struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint64_t width, uint64_t height,
    uint32_t color
);

void xor_rect(
    const struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint64_t width, uint64_t height,
    uint32_t mask
);

void draw_glyph(
    const struct limine_framebuffer *fb, uint64_t x, uint64_t y, const uint16_t glyph[FONT_HEIGHT],
    uint32_t color, uint16_t scale
);

void scroll_up(const struct limine_framebuffer *fb, uint64_t pixels, uint32_t bg_color);

#endif
