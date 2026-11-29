.DEFAULT_GOAL := help

# compile for the PC we will emulate, not for the Mac running make
KERNEL_CC := x86_64-elf-gcc
KERNEL_LD := x86_64-elf-ld
KERNEL_CFLAGS := -std=c11 -ffreestanding -mcmodel=kernel -mgeneral-regs-only -mno-red-zone \
	-fno-stack-protector -fno-pie -Wall -Wextra -Werror -g
override KERNEL_CFLAGS += -Ikernel/std $(EXTRA_CFLAGS) -MMD -MP
KERNEL_COMPILE := $(KERNEL_CC) $(KERNEL_CFLAGS)
KERNEL_CONFIG := $(KERNEL_COMPILE) $(KERNEL_LD)
KERNEL_OBJECTS := build/kernel.o build/console.o build/graphics.o build/font.o build/paging.o \
	build/heap.o build/gdt.o build/idt.o build/pic.o build/pit.o build/keyboard.o build/shell.o \
	build/user.o build/std/string.o
ISO := build/jmcos.iso

shell_quote = '$(subst ','"'"',$(1))'
config_changed = $(shell printf '%s\n' $(call shell_quote,$(1)) | cmp -s - $(2) || printf changed)

include limine.mk

.PHONY: help check-tools format kernel iso run clean FORCE

.DELETE_ON_ERROR:

help:
	@printf '%s\n' \
		'make check-tools    Check required build tools and emulator' \
		'make format         Format kernel C sources and headers' \
		'make kernel         Compile and link the kernel' \
		'make iso            Create a bootable ISO image' \
		'make run            Build the ISO and launch QEMU' \
		'make clean          Remove generated files'

check-tools:
	@command -v $(KERNEL_CC)
	@$(KERNEL_CC) -dumpmachine
	@command -v $(KERNEL_LD)
	@command -v $(HOST_CC)
	@command -v curl
	@command -v tar
	@command -v xorriso
	@command -v qemu-system-x86_64

format:
	find kernel -type f \( -name '*.c' -o -name '*.h' \) ! -path 'kernel/limine.h' \
		-exec clang-format -i {} +

kernel: build/kernel.elf

build/kernel.flags: | build
	@printf '%s\n' $(call shell_quote,$(KERNEL_CONFIG)) > $@.tmp
	@rm -f $(KERNEL_OBJECTS) build/kernel.elf $(ISO)
	@mv $@.tmp $@

build/kernel.o: kernel/main.c Makefile build/kernel.flags
	$(KERNEL_COMPILE) -c $< -o $@

build/%.o: kernel/%.c Makefile build/kernel.flags
	@mkdir -p $(@D)
	$(KERNEL_COMPILE) -c $< -o $@

build/kernel.elf: $(KERNEL_OBJECTS) kernel/linker.ld Makefile
	$(KERNEL_LD) -T kernel/linker.ld -o $@ $(KERNEL_OBJECTS)

build:
	mkdir -p build

$(ISO): build/kernel.elf limine.conf $(LIMINE_INPUTS) $(LIMINE_PREPARED) Makefile
	rm -rf build/iso_root
	mkdir -p build/iso_root/boot/limine build/iso_root/EFI/BOOT
	cp build/kernel.elf build/iso_root/boot/kernel.elf
	cp limine.conf build/iso_root/boot/limine/
	cp build/limine/limine-bios.sys \
		build/limine/limine-bios-cd.bin \
		build/limine/limine-uefi-cd.bin \
		build/iso_root/boot/limine/
	cp build/limine/BOOTX64.EFI build/iso_root/EFI/BOOT/
	xorriso -as mkisofs -R -r -J \
		-b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		-hfsplus -apm-block-size 2048 \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		build/iso_root -o $@
	build/limine/limine bios-install $@

iso: $(ISO)

run: $(ISO)
	@sh scripts/run-qemu.sh qemu-system-x86_64 \
		-accel tcg \
		-m 128M \
		-cdrom $< \
		-boot d \
		-debugcon stdio \
		-no-reboot \
		-no-shutdown

clean:
	rm -rf build

ifneq ($(call config_changed,$(KERNEL_CONFIG),build/kernel.flags),)
build/kernel.flags $(KERNEL_OBJECTS) build/kernel.elf $(ISO): FORCE
endif

FORCE:

-include $(KERNEL_OBJECTS:.o=.d)
