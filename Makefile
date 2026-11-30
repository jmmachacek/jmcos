.DEFAULT_GOAL := help

# compile for the PC we will emulate, not for the Mac running make
TARGET_CC := x86_64-elf-gcc
TARGET_LD := x86_64-elf-ld
TARGET_OBJCOPY := x86_64-elf-objcopy
KERNEL_CFLAGS := -std=c11 -ffreestanding -mcmodel=kernel -mgeneral-regs-only -mno-red-zone \
	-fno-stack-protector -fno-pie -Wall -Wextra -Werror -g
override TARGET_CPPFLAGS += -Iinclude -MMD -MP
override KERNEL_CFLAGS += -Ikernel/std $(EXTRA_CFLAGS) $(TARGET_CPPFLAGS)
KERNEL_COMPILE := $(TARGET_CC) $(KERNEL_CFLAGS)
KERNEL_SOURCES := $(sort $(shell find kernel -type f \( -name '*.c' -o -name '*.S' \)))
USER_OBJECTS := $(patsubst user/%,build/user/%.o,$(wildcard user/*.S))
USER_IMAGES := $(patsubst build/user/%.S.o,build/user/images/%.o,$(USER_OBJECTS))
KERNEL_OBJECTS := $(patsubst kernel/%,build/kernel/%.o,$(KERNEL_SOURCES)) $(USER_IMAGES)
KERNEL_CONFIG := $(KERNEL_COMPILE) $(TARGET_LD) $(TARGET_OBJCOPY) $(KERNEL_OBJECTS)
ISO := build/jmcos.iso

shell_quote = '$(subst ','"'"',$(1))'
config_changed = $(shell printf '%s\n' $(call shell_quote,$(1)) | cmp -s - $(2) || printf changed)

include limine.mk

.PHONY: help check-tools format kernel iso run clean FORCE

.DELETE_ON_ERROR:

help:
	@printf '%s\n' \
		'make check-tools    Check required build tools and emulator' \
		'make format         Format C sources and headers' \
		'make kernel         Compile and link the kernel' \
		'make iso            Create a bootable ISO image' \
		'make run            Build the ISO and launch QEMU' \
		'make clean          Remove generated files'

check-tools:
	@command -v $(TARGET_CC)
	@$(TARGET_CC) -dumpmachine
	@command -v $(TARGET_LD)
	@command -v $(TARGET_OBJCOPY)
	@command -v $(HOST_CC)
	@command -v curl
	@command -v tar
	@command -v xorriso
	@command -v qemu-system-x86_64

format:
	find kernel include -type f \( -name '*.c' -o -name '*.h' \) ! -path 'kernel/limine.h' \
		-exec clang-format -i {} +

kernel: build/kernel.elf

build/kernel.config: | build
	@printf '%s\n' $(call shell_quote,$(KERNEL_CONFIG)) > $@.tmp
	@rm -f $(KERNEL_OBJECTS) build/kernel.elf $(ISO)
	@mv $@.tmp $@

build/kernel/%.c.o: kernel/%.c Makefile build/kernel.config
	@mkdir -p $(@D)
	$(KERNEL_COMPILE) -c $< -o $@

build/kernel/%.S.o: kernel/%.S Makefile build/kernel.config
	@mkdir -p $(@D)
	$(TARGET_CC) $(TARGET_CPPFLAGS) -c $< -o $@

build/kernel.elf: $(KERNEL_OBJECTS) kernel/linker.ld Makefile
	$(TARGET_LD) -z noexecstack -T kernel/linker.ld -o $@ $(KERNEL_OBJECTS)

$(USER_OBJECTS): build/user/%.S.o: user/%.S Makefile build/kernel.config
	@mkdir -p $(@D)
	$(TARGET_CC) $(TARGET_CPPFLAGS) -c $< -o $@

$(USER_OBJECTS:.S.o=.elf): build/user/%.elf: build/user/%.S.o Makefile
	$(TARGET_LD) -Ttext=0x400000 -e _start -o $@ $<

$(USER_OBJECTS:.S.o=.bin): build/user/%.bin: build/user/%.elf Makefile
	$(TARGET_OBJCOPY) -O binary -j .text $< $@

$(USER_IMAGES): build/user/images/%.o: build/user/%.bin Makefile build/kernel.config
	@mkdir -p $(@D)
	$(TARGET_LD) -r -b binary -o $@ $<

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

ifneq ($(call config_changed,$(KERNEL_CONFIG),build/kernel.config),)
build/kernel.config $(KERNEL_OBJECTS) build/kernel.elf $(ISO): FORCE
endif

FORCE:

-include $(KERNEL_OBJECTS:.o=.d) $(USER_OBJECTS:.o=.d)
