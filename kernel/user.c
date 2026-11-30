#include <stddef.h>
#include <string.h>

#include "paging.h"
#include "user.h"

_Static_assert(offsetof(struct user_program, pml4_physical) == 0, "invalid pml4_physical offset");
_Static_assert(offsetof(struct user_program, entry) == 8, "invalid entry offset");
_Static_assert(offsetof(struct user_program, stack_top) == 16, "invalid stack_top offset");
_Static_assert(sizeof(struct user_program) == 24, "user_program must be 24 bytes");

static bool map_user_page(
    struct page_allocator *allocator, uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t flags, size_t page_offset, const void *data, size_t data_size
) {
    if (page_offset >= PAGE_SIZE || data_size > PAGE_SIZE - page_offset) {
        return false;
    }

    uint64_t physical;
    if (!page_alloc(allocator, &physical)) {
        return false;
    }

    uint8_t *page = (uint8_t *)(physical + allocator->hhdm_offset);
    page_zero(page);
    if (data_size > 0) {
        memcpy(page + page_offset, data, data_size);
    }

    if (!map_page(allocator, pml4_physical, virtual_address, physical, flags)) {
        page_free(allocator, physical);
        return false;
    }

    return true;
}

static bool map_user_segment(
    struct page_allocator *allocator, uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t flags, const uint8_t *data, size_t file_size, size_t memory_size
) {
    if (file_size > memory_size || virtual_address >= USER_ADDRESS_LIMIT ||
        memory_size > USER_ADDRESS_LIMIT - virtual_address) {
        return false;
    }

    size_t done = 0;
    while (done < memory_size) {
        uint64_t address = virtual_address + done;
        size_t page_offset = address % PAGE_SIZE;
        uint64_t page_base = address - page_offset;

        size_t chunk = memory_size - done;
        if (chunk > PAGE_SIZE - page_offset) {
            chunk = PAGE_SIZE - page_offset;
        }

        size_t copy_size = 0;
        if (done < file_size) {
            copy_size = chunk < file_size - done ? chunk : file_size - done;
        }

        if (!map_user_page(
                allocator, pml4_physical, page_base, flags, page_offset,
                copy_size ? data + done : NULL, copy_size
            )) {
            return false;
        }

        done += chunk;
    }

    return true;
}

bool user_program_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, const void *image,
    size_t image_size, struct user_program *out
) {
    if (image == NULL || image_size == 0) {
        return false;
    }

    uint64_t pml4_physical;
    if (!address_space_create(allocator, kernel_pml4_physical, &pml4_physical)) {
        return false;
    }

    // code segment
    if (!map_user_segment(
            allocator, pml4_physical, USER_CODE_BASE, PAGE_USER, image, image_size, image_size
        )) {
        address_space_destroy(allocator, pml4_physical);
        return false;
    }

    // stack segment
    if (!map_user_page(
            allocator, pml4_physical, USER_STACK_TOP - PAGE_SIZE, PAGE_USER | PAGE_WRITABLE, 0,
            NULL, 0
        )) {
        address_space_destroy(allocator, pml4_physical);
        return false;
    }

    out->pml4_physical = pml4_physical;
    out->entry = USER_CODE_BASE;     // entry point
    out->stack_top = USER_STACK_TOP; // stack pointer
    return true;
}
