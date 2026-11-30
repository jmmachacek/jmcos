#ifndef JMCOS_ELF_H
#define JMCOS_ELF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ELF_PT_LOAD 1u

#define ELF_PF_X 1u
#define ELF_PF_W 2u

struct elf64_header {
    uint8_t ident[16];
    uint16_t type;
    uint16_t machine;
    uint32_t version;
    uint64_t entry;
    uint64_t phoff;
    uint64_t shoff;
    uint32_t flags;
    uint16_t ehsize;
    uint16_t phentsize;
    uint16_t phnum;
    uint16_t shentsize;
    uint16_t shnum;
    uint16_t shstrndx;
};

_Static_assert(sizeof(struct elf64_header) == 64, "elf64_header size is not 64 bytes");

struct elf64_program_header {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t vaddr;
    uint64_t paddr;
    uint64_t filesz;
    uint64_t memsz;
    uint64_t align;
};

_Static_assert(
    sizeof(struct elf64_program_header) == 56, "elf64_program_header size is not 56 bytes"
);

bool elf64_read_header(const void *image, size_t image_size, struct elf64_header *out);

// pass the unmodified header that elf64_read_header validated for the image
bool elf64_read_program_header(
    const void *image, const struct elf64_header *header, size_t index,
    struct elf64_program_header *out
);

bool elf64_get_load_segment_data(
    const void *image, size_t image_size, const struct elf64_program_header *segment,
    const uint8_t **out
);

#endif
