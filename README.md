# jmcos

A small operating system I am building to understand how operating systems work.

## How we will learn

I write the kernel code. My teacher explains the next concept, gives me a small
exercise, and reviews what I write. Hints come before complete solutions unless
I ask for one. We add infrastructure as we need it and explain each new piece.

Assumed background: basic C, pointers, structs, and terminal compilation.
OS concepts will be introduced along the way.

To start tracking your work, run `git init -b main` from this directory.
No initial commit has been made for you.

## Starting choices

- **C** for the kernel, with assembly introduced when needed.
- **x86-64** as the target CPU architecture.
- **QEMU** as our simulated PC. The host is an Apple Silicon Mac; the target is
  a different machine, so we use an `x86_64-elf` cross-compiler.
- **An existing bootloader** for the first boot. We will choose and integrate it
  when we reach that lesson. Writing our own can be a later exercise.

A kernel is the privileged core of an OS. It will eventually manage memory,
handle hardware events, and decide which code runs. Our first version will do
far less: enter a function we wrote and stay there.

## First checkpoint: compile a kernel function

1. Run `make check-tools` to check that the compiler and emulator are available.
2. Read [the first exercise](kernel/README.md).
3. Write `kernel/main.c` yourself, then run `make kernel-object`.
4. Share your code and your explanation for review.

The build target requires that source file; it will report a missing file until
you create it. A successful compile produces `build/kernel.o`, a relocatable
object file containing machine code. It is **not yet a bootable kernel**.

The Makefile supplies a few initial compiler settings:

- `-std=c11`: choose a C language version explicitly.
- `-ffreestanding`: compile without assuming an ordinary OS-backed C runtime
  or a conventional `main` entry point. This does not supply startup code or a
  library; we will handle those responsibilities ourselves.
- `-mno-red-zone`: avoid an x86-64 stack convention that is unsuitable for our
  eventual interrupt handlers. We will explain stacks and interrupts later.
- `-fno-stack-protector -fno-pie`: avoid compiler features that would require
  runtime support or relocation handling we have not built yet.
- `-Wall -Wextra -Werror -g`: catch mistakes early and retain debug information.

The recipe's `-c` means compile without linking. `$<` and `$@` are Make's names
for the first prerequisite and the output target, respectively.

## Where we go next

After reviewing the first function, we will learn how linking gives code a
memory layout, how a bootloader transfers control to it, and how to prove that
our kernel actually ran. Then we can tackle output, exceptions and interrupts,
memory management, and eventually tasks and user programs, one small exercise
at a time.

## References

- [GCC's freestanding compilation option](https://gcc.gnu.org/onlinedocs/gcc/C-Dialect-Options.html#index-ffreestanding)
- [QEMU's x86 system emulator](https://www.qemu.org/docs/master/system/target-i386.html)
