# Exercise 1: a function without an OS underneath it

An ordinary C application starts with help from a runtime and an existing OS.
Our kernel must eventually provide the services applications rely on.

Create `kernel/main.c` with a function named `kernel_main` that:

- Takes no arguments and returns no value. Use an explicit `(void)` parameter list.
- Remains in an infinite loop, so control never reaches the end of the function.
- Uses no headers, library calls, or assembly for this exercise.

Write the function yourself. An empty loop is enough at this stage.
`kernel_main` is a name we chose; the CPU does not automatically know to call it.
Connecting it to the boot process is a later step.

Before compiling, make a prediction:

1. Why does a kernel need something other than an ordinary application's startup?
2. Why can't we assume `printf` will work here?
3. If the kernel returned, what would determine where execution goes next?

Then run `make kernel-object` from the repository root.
Explain what that command proves and what it does not prove. Share the function
and your reasoning before moving on to linking and booting.
