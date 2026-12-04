#include "process.h"

static struct process processes[32];
static uint64_t next_pid = 1;
static struct process *current_process = NULL;

struct process *process_current(void) {
    return current_process;
}

struct process *process_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, const void *image,
    size_t image_size, size_t argc, const char *const argv[]
) {
    for (size_t i = 0; i < sizeof(processes) / sizeof(processes[0]); ++i) {
        struct process *process = &processes[i];
        if (process->state != PROCESS_UNUSED) {
            continue;
        }

        if (!user_program_create(
                allocator, kernel_pml4_physical, image, image_size, argc, argv, &process->program
            )) {
            return NULL;
        }

        process->pid = next_pid++;
        process->state = PROCESS_RUNNABLE;

        return process;
    }

    return NULL;
}

void process_run(struct process *process) {
    process->state = PROCESS_RUNNING;
    current_process = process;
    process->exit_status = user_enter(&process->program);
    current_process = NULL;
    process->state = PROCESS_ZOMBIE;
}

void process_destroy(struct page_allocator *allocator, struct process *process) {
    address_space_destroy(allocator, process->program.pml4_physical);
    *process = (struct process){0};
}
