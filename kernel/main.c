#include <stddef.h>

#include "console.h"
#include "graphics.h"
#include "page_alloc.h"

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

    struct limine_framebuffer *fb =
        framebuffer_request.response->framebuffers[0];
    if (!(fb->memory_model == LIMINE_FRAMEBUFFER_RGB && fb->bpp == 32 &&
          fb->red_mask_size == 8 && fb->green_mask_size == 8 &&
          fb->blue_mask_size == 8 && fb->red_mask_shift <= 24 &&
          fb->green_mask_shift <= 24 && fb->blue_mask_shift <= 24 &&
          fb->pitch % sizeof(uint32_t) == 0)) {
        debug_write("fatal: framebuffer is not valid\n");
        loop();
    }

    debug_write("framebuffer initialized; switching to console output\n");

    struct console con = {
        .fb = fb,
        .fg_color = make_color(fb, 255, 255, 255),
        .bg_color = make_color(fb, 0, 0, 255),
    };

    console_clear(&con);

    if (memmap_request.response == NULL ||
        memmap_request.response->entry_count == 0) {
        console_write(&con, "fatal: memmap request failed\n");
        loop();
    }

    if (hhdm_request.response == NULL) {
        console_write(&con, "fatal: hhdm request failed\n");
        loop();
    }

    uint64_t usable_bytes = 0;
    struct limine_memmap_entry *usable_entry = NULL;
    for (uint64_t i = 0; i < memmap_request.response->entry_count; ++i) {
        struct limine_memmap_entry *entry = memmap_request.response->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            usable_bytes += entry->length;
            if (usable_entry == NULL && entry->length > 0) {
                usable_entry = entry;
            }
        }
    }
    if (usable_entry == NULL) {
        console_write(&con, "fatal: no usable memory found\n");
        loop();
    }

    console_write(&con, "Framebuffer: ");
    console_write_u64(&con, fb->width);
    console_putc(&con, 'x');
    console_write_u64(&con, fb->height);
    console_putc(&con, '\n');
    console_putc(&con, '\n');

    console_write(&con, "Memory map entries (");
    console_write_u64(&con, memmap_request.response->entry_count);
    console_write(&con, "):\n");
    for (uint64_t i = 0; i < memmap_request.response->entry_count; ++i) {
        console_write(&con, "  base=");
        console_write_hex64(&con, memmap_request.response->entries[i]->base);
        console_write(&con, " length=");
        console_write_hex64(&con, memmap_request.response->entries[i]->length);
        console_write(&con, " type=");
        console_write_hex64(&con, memmap_request.response->entries[i]->type);
        console_putc(&con, '\n');
    }
    console_putc(&con, '\n');

    console_write(&con, "Usable RAM (bytes): ");
    console_write_u64(&con, usable_bytes);
    console_putc(&con, '\n');

    uint64_t hhdm_offset = hhdm_request.response->offset;
    console_write(&con, "HHDM offset: ");
    console_write_hex64(&con, hhdm_offset);
    console_putc(&con, '\n');
    console_write(&con, "Usable physical: ");
    console_write_hex64(&con, usable_entry->base);
    console_putc(&con, '\n');
    console_write(&con, "Usable virtual: ");
    console_write_hex64(&con, usable_entry->base + hhdm_offset);
    console_putc(&con, '\n');
    console_putc(&con, '\n');

    struct page_allocator allocator = {
        .next = usable_entry->base,
        .remaining_pages = usable_entry->length / PAGE_SIZE,
    };

    uint64_t frame1;
    if (!page_alloc(&allocator, &frame1)) {
        console_write(&con, "error: failed to allocate frame1\n");
    } else {
        page_zero((void *)(frame1 + hhdm_offset));
        console_write(&con, "Allocated frame 1: ");
        console_write_hex64(&con, frame1);
        console_putc(&con, '\n');

        volatile uint64_t *words = (volatile uint64_t *)(frame1 + hhdm_offset);
        words[0] = 0x1122334455667788ULL;
        words[PAGE_SIZE / sizeof(*words) - 1] = 0x8877665544332211ULL;

        console_write(&con, "Frame 1 first: ");
        console_write_hex64(&con, words[0]);
        console_putc(&con, '\n');
        console_write(&con, "Frame 1 last: ");
        console_write_hex64(&con, words[PAGE_SIZE / sizeof(*words) - 1]);
        console_putc(&con, '\n');
    }

    uint64_t frame2;
    if (!page_alloc(&allocator, &frame2)) {
        console_write(&con, "error: failed to allocate frame2\n");
    } else {
        page_zero((void *)(frame2 + hhdm_offset));
        console_write(&con, "Allocated frame 2: ");
        console_write_hex64(&con, frame2);
        console_putc(&con, '\n');
    }

    debug_write("success: initialization complete\n");

    loop();
}
