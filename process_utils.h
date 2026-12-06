#ifndef PROCESS_UTILS_H
#define PROCESS_UTILS_H

#include "process.h"

/* Find a process using its PID */
PCB* process_get_by_pid(uint32_t pid);

/* Check whether a process is active */
int process_is_alive(uint32_t pid);

/* Count processes by state */
int process_count_by_state(ProcessState state);

/* Get number of READY processes */
int process_get_ready_count(void);

/* Get currently running process PID */
int process_get_running_pid(void);

/* Get process name using PID */
const char* process_get_name(uint32_t pid);

/* Get number of terminated processes */
int process_get_terminated_count(void);

/* Display information about a specific process */
void process_print_info(uint32_t pid);

#endif
