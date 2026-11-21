.DEFAULT_GOAL := help

# compile for the PC we will emulate, not for the Mac running make
KERNEL_CC := x86_64-elf-gcc
KERNEL_LD := x86_64-elf-ld
KERNEL_CFLAGS := -std=c11 -ffreestanding -mcmodel=kernel -mgeneral-regs-only -mno-red-zone \
	-fno-stack-protector -fno-pie -Wall -Wextra -Werror -g
LIMINE_VERSION := 12.9.6
LIMINE_ARCHIVE := build/limine-$(LIMINE_VERSION).tar.gz
HOST_CC := cc

.PHONY: help check-tools format kernel iso run clean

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

build/kernel.o: kernel/main.c kernel/limine.h kernel/console.h kernel/graphics.h kernel/font.h \
		kernel/paging.h kernel/heap.h kernel/idt.h kernel/pic.h kernel/pit.h kernel/keyboard.h \
		kernel/shell.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/console.o: kernel/console.c kernel/console.h kernel/graphics.h kernel/font.h kernel/limine.h \
		Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/graphics.o: kernel/graphics.c kernel/graphics.h kernel/font.h kernel/limine.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/font.o: kernel/font.c kernel/font.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/paging.o: kernel/paging.c kernel/paging.h kernel/limine.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/heap.o: kernel/heap.c kernel/heap.h kernel/paging.h kernel/limine.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/idt.o: kernel/idt.c kernel/idt.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/pic.o: kernel/pic.c kernel/pic.h kernel/io.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/pit.o: kernel/pit.c kernel/pit.h kernel/io.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/keyboard.o: kernel/keyboard.c kernel/keyboard.h kernel/io.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/shell.o: kernel/shell.c kernel/shell.h kernel/console.h kernel/heap.h kernel/keyboard.h \
		kernel/paging.h kernel/pit.h kernel/limine.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/kernel.elf: build/kernel.o build/console.o build/graphics.o build/font.o build/paging.o \
		build/heap.o build/idt.o build/pic.o build/pit.o build/keyboard.o build/shell.o \
		kernel/linker.ld Makefile
	$(KERNEL_LD) -T kernel/linker.ld -o $@ build/kernel.o build/console.o build/graphics.o \
		build/font.o build/paging.o build/heap.o build/idt.o build/pic.o build/pit.o \
		build/keyboard.o build/shell.o

$(LIMINE_ARCHIVE):
	mkdir -p build
	curl -fL \
		https://github.com/Limine-Bootloader/Limine/releases/download/v$(LIMINE_VERSION)/limine-binary.tar.gz \
		-o $@

build/limine/.prepared: $(LIMINE_ARCHIVE) Makefile
	rm -rf build/limine
	mkdir -p build/limine
	tar -xzf $(LIMINE_ARCHIVE) --strip-components=1 -C build/limine
	$(MAKE) -C build/limine CC=$(HOST_CC)
	touch $@

build/jmcos.iso: build/kernel.elf limine.conf build/limine/.prepared Makefile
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

iso: build/jmcos.iso

# allow Cocoa 2 seconds to cache the corner preference, then unset it globally
run: build/jmcos.iso
	@set -e; \
		corner_reset_pid=; \
		cleanup() { \
			if [ -n "$$corner_reset_pid" ]; then \
				kill "$$corner_reset_pid" 2>/dev/null || :; \
				wait "$$corner_reset_pid" 2>/dev/null || :; \
			fi; \
			defaults delete -g NSConvolutionOverride1 >/dev/null 2>&1 || :; \
		}; \
		trap cleanup EXIT; \
		trap 'exit 129' HUP; \
		trap 'exit 130' INT; \
		trap 'exit 143' TERM; \
		defaults write -g NSConvolutionOverride1 -float 0.01; \
		(sleep 2; defaults delete -g NSConvolutionOverride1 || :) >/dev/null 2>&1 & \
		corner_reset_pid=$$!; \
		qemu-system-x86_64 \
			-accel tcg \
			-m 128M \
			-cdrom $< \
			-boot d \
			-debugcon stdio \
			-no-reboot \
			-no-shutdown

clean:
	rm -rf build
