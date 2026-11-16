.DEFAULT_GOAL := help

# Compile for the PC we will emulate, rather than for the Mac running make.
KERNEL_CC := x86_64-elf-gcc
KERNEL_CFLAGS := -std=c11 -ffreestanding -mcmodel=kernel -mno-red-zone -fno-stack-protector -fno-pie -Wall -Wextra -Werror -g

.PHONY: help check-tools kernel-object clean

help:
	@printf '%s\n' \
	  'make check-tools    Check the cross-compiler and emulator' \
	  'make kernel-object  Compile kernel/main.c after you write it' \
	  'make clean          Remove generated files'

check-tools:
	@command -v $(KERNEL_CC)
	@$(KERNEL_CC) -dumpmachine
	@command -v qemu-system-x86_64

kernel-object: build/kernel.o

build/kernel.o: kernel/main.c Makefile
	mkdir -p build
	$(KERNEL_CC) $(KERNEL_CFLAGS) -c $< -o $@

clean:
	rm -rf build
