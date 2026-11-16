.DEFAULT_GOAL := help

# Compile for the PC we will emulate, rather than for the Mac running make.
KERNEL_CC := x86_64-elf-gcc
KERNEL_LD := x86_64-elf-ld
KERNEL_CFLAGS := -std=c11 -ffreestanding -mcmodel=kernel -mno-red-zone -fno-stack-protector -fno-pie -Wall -Wextra -Werror -g

.PHONY: help check-tools kernel clean

help:
	@printf '%s\n' \
	  'make check-tools    Check the cross-compiler and emulator' \
	  'make kernel         Compile and link the kernel' \
	  'make clean          Remove generated files'

check-tools:
	@command -v $(KERNEL_CC)
	@$(KERNEL_CC) -dumpmachine
	@command -v qemu-system-x86_64

kernel: build/kernel.elf

build/kernel.o: kernel/main.c kernel/limine.h Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

build/kernel.elf: build/kernel.o kernel/linker.ld Makefile
	$(KERNEL_LD) -T kernel/linker.ld -o $@ $<

clean:
	rm -rf build
