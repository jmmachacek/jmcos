#include <stddef.h>
#include <string.h>

#include "elf.h"
#include "paging.h"
#include "user.h"

_Static_assert(offsetof(struct user_program, pml4_physical) == 0, "invalid pml4_physical offset");
_Static_assert(offsetof(struct user_program, entry) == 8, "invalid entry offset");
_Static_assert(offsetof(struct user_program, stack_pointer) == 16, "invalid stack_pointer offset");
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

static bool init_user_stack(
    const struct page_allocator *allocator, uint64_t pml4_physical, size_t argc,
    const char *const argv[], uint64_t *stack_pointer
) {
    uint8_t *stack = user_address_to_kernel(allocator, pml4_physical, USER_STACK_BASE, true);
    if (stack == NULL) {
        return false;
    }

    size_t capacity = PAGE_SIZE / 2;
    if (argc > capacity / sizeof(uint64_t) - 5) {
        return false;
    }

    size_t metadata_size = (argc + 5) * sizeof(uint64_t);
    size_t strings_size = 0;
    for (size_t i = 0; i < argc; ++i) {
        size_t length = strlen(argv[i]) + 1;
        if (length > capacity - metadata_size - strings_size) {
            return false;
        }
        strings_size += length;
    }

    size_t strings_offset = PAGE_SIZE - strings_size;
    size_t metadata_offset = (strings_offset - metadata_size) & ~(size_t)15;

    uint64_t *metadata = (uint64_t *)(stack + metadata_offset);
    metadata[0] = argc;

    for (size_t i = 0; i < argc; ++i) {
        size_t length = strlen(argv[i]) + 1;
        memcpy(stack + strings_offset, argv[i], length);
        metadata[i + 1] = USER_STACK_BASE + strings_offset;
        strings_offset += length;
    }

    // argv terminator, envp terminator, AT_NULL pair
    for (size_t i = 0; i < 4; ++i) {
        metadata[argc + 1 + i] = 0;
    }

    *stack_pointer = USER_STACK_BASE + metadata_offset;

    return true;
}

bool user_program_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, const void *image,
    size_t image_size, size_t argc, const char *const argv[], struct user_program *out
) {
    struct elf64_header header;
    if (!elf64_read_header(image, image_size, &header)) {
        return false;
    }

    uint64_t pml4_physical;
    if (!address_space_create(allocator, kernel_pml4_physical, &pml4_physical)) {
        return false;
    }

    bool entry_found = false;
    for (size_t i = 0; i < header.phnum; ++i) {
        struct elf64_program_header segment;
        if (!elf64_read_program_header(image, &header, i, &segment)) {
            address_space_destroy(allocator, pml4_physical);
            return false;
        }
        if (segment.type != ELF_PT_LOAD) {
            continue;
        }

        const uint8_t *source;
        if (!elf64_get_load_segment_data(image, image_size, &segment, &source)) {
            address_space_destroy(allocator, pml4_physical);
            return false;
        }

        uint64_t flags = PAGE_USER;
        if (segment.flags & ELF_PF_W) {
            flags |= PAGE_WRITABLE;
        }

        if (!map_user_segment(
                allocator, pml4_physical, segment.vaddr, flags, source, segment.filesz,
                segment.memsz
            )) {
            address_space_destroy(allocator, pml4_physical);
            return false;
        }

        if ((segment.flags & ELF_PF_X) && header.entry >= segment.vaddr &&
            header.entry - segment.vaddr < segment.memsz) {
            entry_found = true;
        }
    }
    if (!entry_found) {
        address_space_destroy(allocator, pml4_physical);
        return false;
    }

    // stack segment
    if (!map_user_page(
            allocator, pml4_physical, USER_STACK_BASE, PAGE_USER | PAGE_WRITABLE, 0, NULL, 0
        )) {
        address_space_destroy(allocator, pml4_physical);
        return false;
    }

    uint64_t stack_pointer;
    if (!init_user_stack(allocator, pml4_physical, argc, argv, &stack_pointer)) {
        address_space_destroy(allocator, pml4_physical);
        return false;
    }

    out->pml4_physical = pml4_physical;
    out->entry = header.entry;
    out->stack_pointer = stack_pointer;
    return true;
}
