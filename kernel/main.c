#include <stddef.h>

#include "console.h"
#include "gdt.h"
#include "graphics.h"
#include "heap.h"
#include "idt.h"
#include "io.h"
#include "keyboard.h"
#include "limine.h"
#include "paging.h"
#include "pic.h"
#include "pit.h"
#include "shell.h"
#include "syscall.h"
#include "user.h"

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
    outb(0xe9, byte);
}

static void debug_write(const char *str) {
    while (*str != '\0') {
        debug_putc(*str++);
    }
}

static void debug_write_hex64(uint64_t value) {
    debug_putc('0');
    debug_putc('x');

    static const char digits[] = "0123456789abcdef";
    for (uint64_t shift = 64; shift > 0; shift -= 4) {
        debug_putc(digits[(value >> (shift - 4)) & 0xfULL]);
    }
}

static _Noreturn void halt(void) {
    __asm__ volatile("cli" : : : "memory");
    for (;;) {
        __asm__ volatile("hlt");
    }
}

struct interrupt_frame {
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
};

static _Noreturn void finish_exception(const struct interrupt_frame *frame, uint64_t vector) {
    if ((frame->cs & 3ULL) == 3ULL) {
        user_leave(128ULL + vector);
    }
    halt();
}

static _Noreturn void report_exception(
    const struct interrupt_frame *frame, uint64_t vector, const char *name
) {
    debug_write(name);
    debug_write("\n  rip: ");
    debug_write_hex64(frame->rip);
    debug_putc('\n');

    finish_exception(frame, vector);
}

static _Noreturn void report_exception_with_error(
    const struct interrupt_frame *frame, uint64_t vector, const char *name, uint64_t error_code
) {
    debug_write(name);
    debug_write("\n  error code: ");
    debug_write_hex64(error_code);
    debug_write("\n  rip: ");
    debug_write_hex64(frame->rip);
    debug_putc('\n');

    finish_exception(frame, vector);
}

static _Noreturn __attribute__((interrupt)) void divide_error_handler(
    struct interrupt_frame *frame
) {
    report_exception(frame, 0, "divide error");
}

static _Noreturn __attribute__((interrupt)) void debug_exception_handler(
    struct interrupt_frame *frame
) {
    report_exception(frame, 1, "debug exception");
}

static _Noreturn __attribute__((interrupt)) void breakpoint_exception_handler(
    struct interrupt_frame *frame
) {
    report_exception(frame, 3, "breakpoint exception");
}

static _Noreturn __attribute__((interrupt)) void invalid_opcode_handler(
    struct interrupt_frame *frame
) {
    report_exception(frame, 6, "invalid opcode");
}

static _Noreturn __attribute__((interrupt)) void device_not_available_handler(
    struct interrupt_frame *frame
) {
    report_exception(frame, 7, "device not available");
}

static _Noreturn __attribute__((interrupt)) void segment_not_present_handler(
    struct interrupt_frame *frame, uint64_t error_code
) {
    report_exception_with_error(frame, 11, "segment not present", error_code);
}

static _Noreturn __attribute__((interrupt)) void stack_segment_fault_handler(
    struct interrupt_frame *frame, uint64_t error_code
) {
    report_exception_with_error(frame, 12, "stack segment fault", error_code);
}

static _Noreturn __attribute__((interrupt)) void general_protection_handler(
    struct interrupt_frame *frame, uint64_t error_code
) {
    report_exception_with_error(frame, 13, "general protection fault", error_code);
}

static _Noreturn __attribute__((interrupt)) void page_fault_handler(
    struct interrupt_frame *frame, uint64_t error_code
) {
    uint64_t cr2;
    __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));

    debug_write("page fault:\n  cr2: ");
    debug_write_hex64(cr2);
    debug_write("\n  error code: ");
    debug_write_hex64(error_code);
    debug_write("\n  rip: ");
    debug_write_hex64(frame->rip);
    debug_putc('\n');

    finish_exception(frame, 14);
}

static _Noreturn __attribute__((interrupt)) void floating_point_error_handler(
    struct interrupt_frame *frame
) {
    report_exception(frame, 16, "floating point error");
}

static _Noreturn __attribute__((interrupt)) void alignment_check_handler(
    struct interrupt_frame *frame, uint64_t error_code
) {
    report_exception_with_error(frame, 17, "alignment check", error_code);
}

static _Noreturn __attribute__((interrupt)) void simd_floating_point_exception_handler(
    struct interrupt_frame *frame
) {
    report_exception(frame, 19, "simd floating point exception");
}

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
        halt();
    }

    __asm__ volatile("cli" : : : "memory");
    gdt_init();

    uint64_t code_selector;
    __asm__ volatile("mov %%cs, %0" : "=r"(code_selector));

    // exceptions
    idt_set_interrupt_gate(0, (uintptr_t)divide_error_handler, code_selector, 0);
    idt_set_interrupt_gate(1, (uintptr_t)debug_exception_handler, code_selector, 0);
    idt_set_interrupt_gate(3, (uintptr_t)breakpoint_exception_handler, code_selector, 3);
    idt_set_interrupt_gate(6, (uintptr_t)invalid_opcode_handler, code_selector, 0);
    idt_set_interrupt_gate(7, (uintptr_t)device_not_available_handler, code_selector, 0);
    idt_set_interrupt_gate(11, (uintptr_t)segment_not_present_handler, code_selector, 0);
    idt_set_interrupt_gate(12, (uintptr_t)stack_segment_fault_handler, code_selector, 0);
    idt_set_interrupt_gate(13, (uintptr_t)general_protection_handler, code_selector, 0);
    idt_set_interrupt_gate(14, (uintptr_t)page_fault_handler, code_selector, 0);
    idt_set_interrupt_gate(16, (uintptr_t)floating_point_error_handler, code_selector, 0);
    idt_set_interrupt_gate(17, (uintptr_t)alignment_check_handler, code_selector, 0);
    idt_set_interrupt_gate(19, (uintptr_t)simd_floating_point_exception_handler, code_selector, 0);

    // interrupts
    idt_set_interrupt_gate(0x20, (uintptr_t)timer_handler, code_selector, 0);
    idt_set_interrupt_gate(0x21, (uintptr_t)keyboard_handler, code_selector, 0);
    idt_set_interrupt_gate(0x80, (uintptr_t)syscall_entry, code_selector, 3);

    idt_load();

    pic_init();
    pit_init();
    pic_use_legacy_routing();
    pic_set_master_mask(0xFC); // allow IRQ0 and IRQ1 through the PIC
    __asm__ volatile("sti" : : : "memory");

    if (framebuffer_request.response == NULL ||
        framebuffer_request.response->framebuffer_count == 0) {
        debug_write("fatal: framebuffer request failed\n");
        halt();
    }

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];
    if (!(fb->memory_model == LIMINE_FRAMEBUFFER_RGB && fb->bpp == 32 && fb->red_mask_size == 8 &&
            fb->green_mask_size == 8 && fb->blue_mask_size == 8 && fb->red_mask_shift <= 24 &&
            fb->green_mask_shift <= 24 && fb->blue_mask_shift <= 24 &&
            fb->pitch % sizeof(uint32_t) == 0)) {
        debug_write("fatal: framebuffer is not valid\n");
        halt();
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
        halt();
    }

    if (hhdm_request.response == NULL) {
        console_write(&con, "fatal: hhdm request failed\n");
        halt();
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
        halt();
    }

    shell_run(&con, &heap);

    console_write(&con, "fatal: failed to allocate memory for shell input buffer\n");
    halt();
}
