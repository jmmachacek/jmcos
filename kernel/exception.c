#include "exception.h"
#include "cpu.h"
#include "debug.h"
#include "idt.h"
#include "process.h"

static _Noreturn void finish_exception(const struct interrupt_frame *frame, uint64_t vector) {
    if ((frame->cs & 3ULL) == 3ULL) {
        process_exit(128ULL + vector);
    }
    cpu_halt();
}

static _Noreturn void report_exception(
    const struct interrupt_frame *frame, uint64_t vector, const char *name
) {
    debug_writef("%s\n  rip: 0x%016lx\n", name, frame->rip);

    finish_exception(frame, vector);
}

static _Noreturn void report_exception_with_error(
    const struct interrupt_frame *frame, uint64_t vector, const char *name, uint64_t error_code
) {
    debug_writef("%s\n  error code: 0x%016lx\n  rip: 0x%016lx\n", name, error_code, frame->rip);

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

    debug_writef(
        "page fault:\n  cr2: 0x%016lx\n  error code: 0x%016lx\n  rip: 0x%016lx\n", cr2, error_code,
        frame->rip
    );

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

void exception_init(uint16_t code_selector) {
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
}
