#include <stddef.h>

#include "console.h"
#include "graphics.h"
#include "heap.h"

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

static uint64_t read_cr3(void) {
    uint64_t cr3;
    __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
    return cr3;
}

static void loop(void) {
    while (1) {
    }
}

void kernel_main(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        debug_write("fatal: base revision not supported by bootloader\n");
        loop();
    }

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
        .fg_color = make_color(fb, 255, 255, 255),
        .bg_color = make_color(fb, 0, 0, 255),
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
    uint64_t pml4_physical = read_cr3() & 0x000ffffffffff000ULL;
    if (!heap_init(&heap, &allocator, pml4_physical)) {
        console_write(&con, "fatal: failed to initialize kernel heap\n");
        loop();
    }

    int *arr = kmalloc(&heap, sizeof(int) * 10);
    if (arr == NULL) {
        console_write(&con, "fatal: failed to allocate array\n");
        loop();
    }

    for (int i = 0; i < 10; ++i) {
        arr[i] = i + 1;
    }

    for (int i = 0; i < 10; ++i) {
        console_write_u64(&con, arr[i]);
        console_putc(&con, '\n');
    }

    loop();
}
