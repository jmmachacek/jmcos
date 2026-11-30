#include <string.h>

#include "elf.h"

#define EI_CLASS 4u
#define EI_DATA 5u
#define EI_VERSION 6u

#define ELFCLASS64 2u
#define ELFDATA2LSB 1u
#define EV_CURRENT 1u
#define ET_EXEC 2u
#define EM_X86_64 62u
#define PN_XNUM 0xffffu

static const uint8_t elf_magic[] = {0x7f, 'E', 'L', 'F'};

bool elf64_read_header(const void *image, size_t image_size, struct elf64_header *out) {
    if (image == NULL || image_size < sizeof(struct elf64_header)) {
        return false;
    }

    struct elf64_header header;
    memcpy(&header, image, sizeof(header));

    if (memcmp(header.ident, elf_magic, sizeof(elf_magic)) != 0) {
        return false;
    }
    if (header.ident[EI_CLASS] != ELFCLASS64 || header.ident[EI_DATA] != ELFDATA2LSB ||
        header.ident[EI_VERSION] != EV_CURRENT) {
        return false;
    }
    if (header.type != ET_EXEC || header.machine != EM_X86_64 || header.version != EV_CURRENT) {
        return false;
    }
    if (header.ehsize != sizeof(struct elf64_header) ||
        header.phentsize != sizeof(struct elf64_program_header)) {
        return false;
    }
    if (header.phnum == 0 || header.phnum == PN_XNUM) {
        return false;
    }

    size_t table_size = (size_t)header.phnum * header.phentsize;
    if (header.phoff > image_size || table_size > image_size - header.phoff) {
        return false;
    }

    *out = header;
    return true;
}

bool elf64_read_program_header(
    const void *image, const struct elf64_header *header, size_t index,
    struct elf64_program_header *out
) {
    if (index >= header->phnum) {
        return false;
    }

    size_t offset = header->phoff + index * header->phentsize;
    memcpy(out, (const uint8_t *)image + offset, sizeof(*out));

    return true;
}

bool elf64_get_load_segment_data(
    const void *image, size_t image_size, const struct elf64_program_header *segment,
    const uint8_t **out
) {
    if (segment->type != ELF_PT_LOAD || segment->filesz > segment->memsz) {
        return false;
    }

    if (segment->filesz == 0) {
        *out = NULL;
        return true;
    }

    if (segment->offset > image_size || segment->filesz > image_size - segment->offset) {
        return false;
    }

    *out = (const uint8_t *)image + segment->offset;
    return true;
}
