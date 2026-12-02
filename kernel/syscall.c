#include <stddef.h>

#include <sys/errno.h>
#include <sys/syscall.h>

#include "keyboard.h"
#include "paging.h"
#include "syscall.h"
#include "user.h"

_Static_assert(offsetof(struct syscall_frame, r15) == 0, "invalid r15 offset");
_Static_assert(offsetof(struct syscall_frame, r14) == 8, "invalid r14 offset");
_Static_assert(offsetof(struct syscall_frame, r13) == 16, "invalid r13 offset");
_Static_assert(offsetof(struct syscall_frame, r12) == 24, "invalid r12 offset");
_Static_assert(offsetof(struct syscall_frame, r11) == 32, "invalid r11 offset");
_Static_assert(offsetof(struct syscall_frame, r10) == 40, "invalid r10 offset");
_Static_assert(offsetof(struct syscall_frame, r9) == 48, "invalid r9 offset");
_Static_assert(offsetof(struct syscall_frame, r8) == 56, "invalid r8 offset");
_Static_assert(offsetof(struct syscall_frame, rdi) == 64, "invalid rdi offset");
_Static_assert(offsetof(struct syscall_frame, rsi) == 72, "invalid rsi offset");
_Static_assert(offsetof(struct syscall_frame, rbp) == 80, "invalid rbp offset");
_Static_assert(offsetof(struct syscall_frame, rdx) == 88, "invalid rdx offset");
_Static_assert(offsetof(struct syscall_frame, rcx) == 96, "invalid rcx offset");
_Static_assert(offsetof(struct syscall_frame, rbx) == 104, "invalid rbx offset");
_Static_assert(offsetof(struct syscall_frame, rax) == 112, "invalid rax offset");
_Static_assert(offsetof(struct syscall_frame, rip) == 120, "invalid rip offset");
_Static_assert(offsetof(struct syscall_frame, cs) == 128, "invalid cs offset");
_Static_assert(offsetof(struct syscall_frame, rflags) == 136, "invalid rflags offset");
_Static_assert(offsetof(struct syscall_frame, rsp) == 144, "invalid rsp offset");
_Static_assert(offsetof(struct syscall_frame, ss) == 152, "invalid ss offset");
_Static_assert(sizeof(struct syscall_frame) == 160, "syscall_frame must be 160 bytes");

static struct console *current_console;
static const struct page_allocator *current_allocator;
static const struct user_program *current_program;

void syscall_set_context(
    struct console *con, const struct page_allocator *allocator, const struct user_program *program
) {
    current_console = con;
    current_allocator = allocator;
    current_program = program;
}

static long syscall_read(uint64_t fd, uint64_t address, uint64_t length) {
    if (fd != 0) {
        return -EBADF;
    }

    if (length == 0) {
        return 0;
    }

    uint8_t *dst =
        user_address_to_kernel(current_allocator, current_program->pml4_physical, address, true);
    if (dst == NULL) {
        return -EFAULT;
    }

    for (;;) {
        int key;
        if (!keyboard_read_key(&key)) {
            __asm__ volatile("sti\n\thlt\n\tcli" : : : "memory");
            continue;
        }

        if (key >= 0 && key <= 0x7f) {
            *dst = (uint8_t)key;
            return 1;
        }
    }
}

static long syscall_write(uint64_t fd, uint64_t address, uint64_t length) {
    if (fd != 1 && fd != 2) {
        return -EBADF;
    }

    if (length == 0) {
        return 0;
    }

    if (address >= USER_ADDRESS_LIMIT || length > USER_ADDRESS_LIMIT - address) {
        return -EFAULT;
    }

    uint64_t end = address + length;
    uint64_t page = address & ~(PAGE_SIZE - 1);
    for (; page < end; page += PAGE_SIZE) {
        if (user_address_to_kernel(
                current_allocator, current_program->pml4_physical, page, false
            ) == NULL) {
            return -EFAULT;
        }
    }

    while (address < end) {
        const uint8_t *bytes = user_address_to_kernel(
            current_allocator, current_program->pml4_physical, address, false
        );

        uint64_t count = PAGE_SIZE - (address % PAGE_SIZE);
        if (count > end - address) {
            count = end - address;
        }

        for (uint64_t i = 0; i < count; ++i) {
            console_putc(current_console, (char)bytes[i]);
        }

        address += count;
    }

    return length;
}

void syscall_dispatch(struct syscall_frame *frame) {
    if ((frame->cs & 3) != 3 || (current_console == NULL) || (current_allocator == NULL) ||
        (current_program == NULL)) {
        frame->rax = -EPERM;
        return;
    }

    switch (frame->rax) {
    case SYSCALL_EXIT: {
        user_leave(frame->rdi);
    }
    case SYSCALL_READ: {
        frame->rax = syscall_read(frame->rdi, frame->rsi, frame->rdx);
        break;
    }
    case SYSCALL_WRITE: {
        frame->rax = syscall_write(frame->rdi, frame->rsi, frame->rdx);
        break;
    }
    // unsupported syscall
    default: {
        frame->rax = -ENOSYS;
        break;
    }
    }
}
