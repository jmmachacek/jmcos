#ifndef JMCOS_GRAPHICS_H
#define JMCOS_GRAPHICS_H

#include "limine.h"

uint32_t make_color(const struct limine_framebuffer *fb, uint8_t red,
                    uint8_t green, uint8_t blue);

void fill_rect(const struct limine_framebuffer *fb, uint64_t x, uint64_t y,
               uint64_t width, uint64_t height, uint32_t color);

void draw_glyph8(const struct limine_framebuffer *fb, uint64_t x, uint64_t y,
                 const uint8_t glyph[8], uint32_t color);

void draw_text8(const struct limine_framebuffer *fb, uint64_t x, uint64_t y,
                const char *text, uint32_t color);

#endif
