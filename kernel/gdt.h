#ifndef JMCOS_GDT_H
#define JMCOS_GDT_H

#define GDT_USER_CODE_SELECTOR 0x23
#define GDT_USER_DATA_SELECTOR 0x1b

void gdt_init(void);

#endif
