# jmcos

A small operating system I am building to understand how operating systems work.

## How we will learn

I write the kernel code. My teacher explains the next concept, gives me a small
exercise, and reviews what I write. Hints come before complete solutions unless
I ask for one. We add infrastructure as we need it and explain each new piece.

Assumed background: basic C, pointers, structs, and terminal compilation.
OS concepts will be introduced along the way.

## Current checkpoint

- **C** for the kernel, with assembly introduced when needed.
- **x86-64** as the target CPU architecture.
- **QEMU** as our simulated PC. The host is an Apple Silicon Mac; the target is
  a different machine, so we use an `x86_64-elf` cross-compiler.
- **Limine 12.9.6** as the bootloader, pinned in the Makefile. Writing our own
  bootloader can be a later exercise.

A kernel is the privileged core of an OS. It will eventually manage memory,
handle hardware events, and decide which code runs. The current kernel boots,
checks support for Limine protocol base revision 6, prints `K` through QEMU's
debug console, and stays in an infinite loop.

## Required tools

- Make and a host C compiler (`cc`).
- The `x86_64-elf-gcc` cross-compiler and `x86_64-elf-ld` linker.
- `curl` and `tar` to download and extract Limine.
- `xorriso` to create the bootable ISO.
- `qemu-system-x86_64` to run the simulated PC.

The host compiler builds Limine's installer to run on the Mac. The cross-compiler
builds the kernel to run on the simulated x86-64 PC. `clangd` and `clang-format`
are optional editor tools.

## Build and boot

Run these commands from the repository root:

```sh
make check-tools
make kernel
make iso
```

`make kernel` compiles `kernel/main.c` into `build/kernel.o` and links it into
`build/kernel.elf`. The ELF file contains the kernel's code, memory layout, and
entry point.

`make iso` builds the kernel as needed, downloads the pinned Limine release,
builds its host installer, and packages everything into `build/jmcos.iso`.
The initial download needs an internet connection. Limine is cached under
`build/`; subsequent unchanged builds do no work. `make -j4 iso` allows
independent build steps to run in parallel.

Boot the ISO using QEMU's BIOS path:

```sh
qemu-system-x86_64 \
    -accel tcg \
    -m 128M \
    -cdrom build/jmcos.iso \
    -boot d \
    -debugcon stdio \
    -no-reboot \
    -no-shutdown
```

`-accel tcg` emulates the x86 CPU on the ARM Mac. QEMU gives the guest 128 MiB
of RAM and boots the ISO as a CD. Limine's menu automatically selects `jmcos`
after three seconds; Enter selects it immediately.

Look for `K` in the terminal where QEMU was launched. It means execution reached
the kernel and the revision-support check passed. `!` means execution reached
the failure branch of that check. The kernel does not draw on the guest screen
yet; `-debugcon stdio` captures bytes written to I/O port `0xe9`. Close QEMU or
press Ctrl+C in its launching terminal to stop it.

Run `make` or `make help` to list available targets. `make clean` removes all of
`build/`, including the ISO, downloaded Limine archive, and installer. The next
`make iso` downloads and prepares Limine again.

## Source and build layout

- `kernel/main.c`: boot-protocol metadata, revision check, and debug output.
- `kernel/limine.h`: the Limine protocol's C types and constants.
- `kernel/linker.ld`: entry point and high-address memory layout, with separate
  writable metadata and executable code segments.
- `limine.conf`: boot menu and kernel path inside the ISO. Edit this root file;
  the build copies it into the image.
- `Makefile`: compilation, linking, Limine preparation, ISO creation, and cleanup.
- `build/`: generated files, excluded from Git. `iso_root/` stages the image's
  contents; `limine/.prepared` records successful extraction and host compilation.

Make tracks file timestamps and prerequisites. A source or header change triggers
compilation, linking, and ISO creation; a linker-script change triggers linking
and ISO creation; a boot-config change triggers ISO creation. Build-rule changes
also invalidate the relevant outputs through their `Makefile` prerequisites.

## Compiler and editor settings

The Makefile supplies a few initial compiler settings:

- `-std=c11`: choose a C language version explicitly.
- `-ffreestanding`: compile without assuming an ordinary OS-backed C runtime
  or a conventional `main` entry point. This does not supply startup code or a
  library; we will handle those responsibilities ourselves.
- `-mcmodel=kernel`: generate code assuming the kernel's code and data live in
  the high-address region chosen by our linker script. This controls address
  assumptions; it does not switch the CPU into kernel mode.
- `-mno-red-zone`: avoid an x86-64 stack convention that is unsuitable for our
  eventual interrupt handlers. We will explain stacks and interrupts later.
- `-fno-stack-protector -fno-pie`: avoid compiler features that would require
  runtime support or relocation handling we have not built yet.
- `-Wall -Wextra -Werror -g`: catch mistakes early and retain debug information.

The recipe's `-c` means compile without linking. `$<` and `$@` are Make's names
for the first prerequisite and the output target, respectively.

`.clangd` configures editor analysis for a freestanding x86-64 ELF target.
`.clang-format` uses four-space indentation. The small `clang-format off/on`
block in `main.c` preserves the layout of its GNU attribute declarations.

## Where we go next

Compilation, linking, the bootloader handshake, first boot, and repeatable ISO
creation are in place. Next we can add more useful output, exceptions and
interrupts, memory management, and eventually tasks and user programs, one small
exercise at a time.

## References

- [GCC's freestanding compilation option](https://gcc.gnu.org/onlinedocs/gcc/C-Dialect-Options.html#index-ffreestanding)
- [QEMU's x86 system emulator](https://www.qemu.org/docs/master/system/target-i386.html)
- [Limine boot protocol](https://github.com/Limine-Bootloader/limine-protocol/blob/trunk/PROTOCOL.md)
- [Limine image creation](https://github.com/Limine-Bootloader/Limine/blob/v12.9.6/USAGE.md)
