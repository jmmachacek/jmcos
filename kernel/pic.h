#ifndef JMCOS_PIC_H
#define JMCOS_PIC_H

#include <stdint.h>

void pic_init(void);

void pic_eoi_master(void);

void pic_use_legacy_routing(void);

void pic_set_master_mask(uint8_t mask);

#endif
