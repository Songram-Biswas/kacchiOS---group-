#include "process_utils.h"
#include "serial.h"

/*
 * Find a process using its PID.
 * Returns PCB pointer if found, otherwise NULL.
 */
PCB* process_get_by_pid(uint32_t pid) {

    if (pid == 0)
        return NULL;

    for (int i = 0; i < MAX_PROCESSES; i++) {

        if (process_table[i].state != PROCESS_UNUSED &&
            process_table[i].pid == pid) {

            return &process_table[i];
        }
    }

    return NULL;
}


/*
 * Check whether a process is READY or RUNNING.
 */
int process_is_alive(uint32_t pid) {

    PCB* process = process_get_by_pid(pid);

    if (process == NULL)
        return 0;

    return (process->state == PROCESS_READY ||
            process->state == PROCESS_RUNNING);
}


/*
 * Count processes having a specific state.
 */
int process_count_by_state(ProcessState state) {

    int count = 0;

    for (int i = 0; i < MAX_PROCESSES; i++) {

        if (process_table[i].state == state) {
            count++;
        }
    }

    return count;
}


/*
 * Get total READY processes.
 */
int process_get_ready_count(void) {

    return process_count_by_state(PROCESS_READY);
}


/*
 * Get PID of currently running process.
 * Returns -1 if no process is running.
 */
int process_get_running_pid(void) {

    if (current_slot < 0 || current_slot >= MAX_PROCESSES)
        return -1;

    if (process_table[current_slot].state != PROCESS_RUNNING)
        return -1;

    return (int)process_table[current_slot].pid;
}


/*
 * Get process name using PID.
 * Returns NULL if process does not exist.
 */
const char* process_get_name(uint32_t pid) {

    PCB* process = process_get_by_pid(pid);

    if (process == NULL)
        return NULL;

    return process->name;
}


/*
 * Get total terminated processes.
 */
int process_get_terminated_count(void) {

    return process_count_by_state(PROCESS_TERMINATED);
}


/*
 * Print detailed information about a process.
 */
void process_print_info(uint32_t pid) {

    PCB* process = process_get_by_pid(pid);

    if (process == NULL) {
        serial_puts("Process not found!\n");
        return;
    }

    serial_puts("\n--- Process Information ---\n");

    serial_puts("PID: ");
    serial_put_int((int32_t)process->pid);

    serial_puts("\nName: ");
    serial_puts(process->name);

    serial_puts("\nState: ");

    switch (process->state) {

        case PROCESS_READY:
            serial_puts("READY");
            break;

        case PROCESS_RUNNING:
            serial_puts("RUNNING");
            break;

        case PROCESS_TERMINATED:
            serial_puts("TERMINATED");
            break;

        default:
            serial_puts("UNKNOWN");
            break;
    }

    serial_puts("\nESP: ");
    serial_put_hex(process->esp);

    serial_puts("\n---------------------------\n");
}
