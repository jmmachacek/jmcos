#include <string.h>

#include "elf.h"

bool elf64_read_header(const void *image, size_t image_size, struct elf64_header *out) {
    if (image == NULL || image_size < sizeof(struct elf64_header)) {
        return false;
    }

    struct elf64_header header;
    memcpy(&header, image, sizeof(header));

    if (header.ident[0] != 0x7f || header.ident[1] != 'E' || header.ident[2] != 'L' ||
        header.ident[3] != 'F') {
        return false;
    }
    // 64-bit, little-endian, version 1
    if (header.ident[4] != 2 || header.ident[5] != 1 || header.ident[6] != 1) {
        return false;
    }
    // executable, x86-64, version 1
    if (header.type != 2 || header.machine != 62 || header.version != 1) {
        return false;
    }
    if (header.ehsize != sizeof(struct elf64_header) ||
        header.phentsize != sizeof(struct elf64_program_header)) {
        return false;
    }
    if (header.phnum == 0 || header.phnum == 0xffff) {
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
