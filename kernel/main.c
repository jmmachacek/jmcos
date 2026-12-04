#include <stddef.h>

#include <sys/syscall.h>

#include "console.h"
#include "cpu.h"
#include "debug.h"
#include "exception.h"
#include "gdt.h"
#include "graphics.h"
#include "heap.h"
#include "idt.h"
#include "keyboard.h"
#include "limine.h"
#include "paging.h"
#include "pic.h"
#include "pit.h"
#include "shell.h"
#include "syscall.h"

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

static __attribute__((interrupt)) void timer_handler(struct interrupt_frame *frame) {
    (void)frame;
    pit_on_irq();
    pic_eoi_master();
}

static __attribute__((interrupt)) void keyboard_handler(struct interrupt_frame *frame) {
    (void)frame;
    keyboard_on_irq();
    pic_eoi_master();
}

void kernel_main(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        debug_write("fatal: base revision not supported by bootloader\n");
        cpu_halt();
    }

    __asm__ volatile("cli" : : : "memory");
    gdt_init();

    uint64_t code_selector;
    __asm__ volatile("mov %%cs, %0" : "=r"(code_selector));
    exception_init(code_selector);

    // interrupts
    idt_set_interrupt_gate(0x20, (uintptr_t)timer_handler, code_selector, 0);
    idt_set_interrupt_gate(0x21, (uintptr_t)keyboard_handler, code_selector, 0);
    idt_set_interrupt_gate(SYSCALL_VECTOR, (uintptr_t)syscall_entry, code_selector, 3);

    idt_load();

    pic_init();
    pit_init();
    pic_use_legacy_routing();
    pic_set_master_mask(0xFC); // allow IRQ0 and IRQ1 through the PIC
    __asm__ volatile("sti" : : : "memory");

    if (framebuffer_request.response == NULL ||
        framebuffer_request.response->framebuffer_count == 0) {
        debug_write("fatal: framebuffer request failed\n");
        cpu_halt();
    }

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];
    if (!(fb->memory_model == LIMINE_FRAMEBUFFER_RGB && fb->bpp == 32 && fb->red_mask_size == 8 &&
            fb->green_mask_size == 8 && fb->blue_mask_size == 8 && fb->red_mask_shift <= 24 &&
            fb->green_mask_shift <= 24 && fb->blue_mask_shift <= 24 &&
            fb->pitch % sizeof(uint32_t) == 0)) {
        debug_write("fatal: framebuffer is not valid\n");
        cpu_halt();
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
        cpu_halt();
    }

    if (hhdm_request.response == NULL) {
        console_write(&con, "fatal: hhdm request failed\n");
        cpu_halt();
    }

    struct page_allocator allocator = {
        .memmap = memmap_request.response,
        .hhdm_offset = hhdm_request.response->offset,
    };

    struct kernel_heap heap;
    uint64_t pml4_physical;
    __asm__ volatile("mov %%cr3, %0" : "=r"(pml4_physical));
    pml4_physical &= PAGE_ADDRESS_MASK;
    if (!heap_init(&heap, &allocator, pml4_physical)) {
        console_write(&con, "fatal: failed to initialize kernel heap\n");
        cpu_halt();
    }

    syscall_init(&con, &allocator);
    shell_run(&con, &heap);

    console_write(&con, "fatal: failed to allocate memory for shell input buffer\n");
    cpu_halt();
}
