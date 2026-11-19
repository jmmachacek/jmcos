ENTRY(kernel_main)

PHDRS {
    requests PT_LOAD FLAGS(6);
    text PT_LOAD FLAGS(5);
}

SECTIONS {
    . = 0xffffffff80000000;

    .limine_requests : {
        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))
    } :requests

    .data : {
        *(.data .data.*)
    } :requests

    .bss : {
        *(.bss .bss.*)
    } :requests

    . = ALIGN(0x1000);

    .text : {
        *(.text .text.*)
    } :text
}
