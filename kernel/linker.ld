ENTRY(kernel_main)

PHDRS {
    text PT_LOAD FLAGS(5);
}

SECTIONS {
    . = 0xffffffff80000000;

    .text : {
        *(.text .text.*)
    } :text
}
