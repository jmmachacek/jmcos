#include "process.h"
#include "gdt.h"

static struct process processes[32];
static uint64_t next_pid = 1;
static struct process *current_process = NULL;
static size_t next_process_index = 0;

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
        process->context = (struct cpu_context){
            .rip = process->program.entry,
            .cs = GDT_USER_CODE_SELECTOR,
            .rflags = 0x202,
            .rsp = process->program.stack_pointer,
            .ss = GDT_USER_DATA_SELECTOR,
        };
        process->state = PROCESS_RUNNABLE;

        return process;
    }

    return NULL;
}

void process_run(struct process *process) {
    __asm__ volatile("cli" : : : "memory");

    while (process->state != PROCESS_ZOMBIE) {
        if (!process_schedule()) {
            __asm__ volatile("sti\n\thlt\n\tcli" : : : "memory");
        }
    }

    __asm__ volatile("sti" : : : "memory");
}

bool process_schedule(void) {
    size_t processes_capacity = sizeof(processes) / sizeof(processes[0]);

    for (size_t i = 0; i < processes_capacity; ++i) {
        struct process *process = &processes[next_process_index++];
        if (next_process_index == processes_capacity) {
            next_process_index = 0;
        }
        if (process->state != PROCESS_RUNNABLE) {
            continue;
        }

        process->state = PROCESS_RUNNING;
        current_process = process;
        user_enter(process->program.pml4_physical, &process->context);
        current_process = NULL;

        return true;
    }
    return false;
}

_Noreturn void process_exit(uint64_t status) {
    current_process->exit_status = status;
    current_process->state = PROCESS_ZOMBIE;
    user_leave();
}

_Noreturn void process_yield(const struct cpu_context *context) {
    current_process->context = *context;
    current_process->state = PROCESS_RUNNABLE;
    user_leave();
}

void process_destroy(struct page_allocator *allocator, struct process *process) {
    address_space_destroy(allocator, process->program.pml4_physical);
    *process = (struct process){0};
}

_Noreturn void process_block(const struct cpu_context *context, enum process_wait_reason reason) {
    current_process->context = *context;
    current_process->wait_reason = reason;
    current_process->state = PROCESS_BLOCKED;
    user_leave();
}

struct process *process_find_waiter(enum process_wait_reason reason) {
    for (size_t i = 0; i < sizeof(processes) / sizeof(processes[0]); ++i) {
        struct process *process = &processes[i];
        if (process->state == PROCESS_BLOCKED && process->wait_reason == reason) {
            return process;
        }
    }
    return NULL;
}

void process_wake(struct process *process) {
    process->wait_reason = PROCESS_WAIT_NONE;
    process->state = PROCESS_RUNNABLE;
}
