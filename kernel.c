#include "types.h"
#include "serial.h"
#include "string.h"
#include "memory.h"
#include "process.h"
#include "scheduler.h"
#include "process_utils.h"

extern uint8_t __kernel_end[];
#define MAX_INPUT 128

static void print_int(int32_t val) {
    if (val == 0) serial_putc('0');
    else serial_put_int(val);
}

static int starts_with_cmd(const char* input, const char* cmd) {
    int i = 0;
    while (cmd[i] != '\0') {
        if (input[i] != cmd[i]) return 0;
        i++;
    }
    return (input[i] == '\0' || input[i] == ' ');
}

static int parse_pid(const char* s) {
    int val = 0;
    while (*s == ' ') s++;
    if (*s == '\0') return -1;

    while (*s >= '0' && *s <= '9') {
        val = val * 10 + (*s - '0');
        if (val > 100000) return -1;
        s++;
    }
    while (*s == ' ') s++;
    if (*s != '\0' || val <= 0) return -1;
    return val;
}

void process_alpha(void) {
    for (int i = 1; i <= 3; i++) {
        serial_puts("[Alpha | PID ");
        print_int(process_get_running_pid());
        serial_puts("] Running iteration ");
        print_int(i);
        serial_puts("/3 - Computing squares: ");
        print_int(i * i);
        serial_puts("\n");
        schedule_yield();
    }
    serial_puts("[Alpha] Workload complete.\n");
}

void process_beta(void) {
    int a = 0, b = 1;
    for (int i = 1; i <= 3; i++) {
        int next = a + b;
        a = b;
        b = next;
        serial_puts("[Beta | PID ");
        print_int(process_get_running_pid());
        serial_puts("] Running iteration ");
        print_int(i);
        serial_puts("/3 - Fibonacci value: ");
        print_int(b);
        serial_puts("\n");
        schedule_yield();
    }
    serial_puts("[Beta] Workload complete.\n");
}

void process_gamma(void) {
    for (int i = 1; i <= 3; i++) {
        serial_puts("[Gamma | PID ");
        print_int(process_get_running_pid());
        serial_puts("] Running iteration ");
        print_int(i);
        serial_puts("/3 - Testing heap allocation...\n");

        uint32_t* buf = (uint32_t*)kmalloc(64);
        if (buf != NULL) {
            buf[0] = (uint32_t)(i * 100);
            serial_puts("[Gamma] Allocated buffer at ");
            serial_put_hex((uint32_t)buf);
            serial_puts(" (val=");
            print_int((int32_t)buf[0]);
            serial_puts(")\n");
            kfree(buf);
        } else {
            serial_puts("[Gamma] Heap allocation failed!\n");
        }
        schedule_yield();
    }
    serial_puts("[Gamma] Workload complete.\n");
}

void process_utils_demo(void) {
    int found = 0;

    serial_puts("\n--- Process Utility Summary ---\n");
    serial_puts("Ready Processes: ");
    print_int(process_get_ready_count());
    serial_puts("\nTerminated Processes: ");
    print_int(process_get_terminated_count());
    serial_puts("\nFree PCB Slots: ");
    print_int(process_count_by_state(PROCESS_UNUSED));
    serial_puts("\nRunning PID: ");
    print_int(process_get_running_pid());
    serial_puts("\n");

    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].state != PROCESS_UNUSED) {
            uint32_t pid = process_table[i].pid;
            const char* name = process_get_name(pid);
            found = 1;

            serial_puts("\nChecking PID: ");
            print_int((int32_t)pid);
            serial_puts(" | Name: ");
            serial_puts(name != NULL ? name : "unknown");
            serial_puts(" | Is Alive: ");
            print_int(process_is_alive(pid));
            process_print_info(pid);
        }
    }

    if (!found) {
        serial_puts("(No processes created yet)\n");
    }
    serial_puts("-------------------------------\n");
}

static void print_help(void) {
    serial_puts("\nAvailable Commands:\n");
    serial_puts("  help       - Show this command list\n");
    serial_puts("  mem        - Display memory manager status\n");
    serial_puts("  ps         - Display process table (PCB)\n");
    serial_puts("  utils      - Show process utility summary\n");
    serial_puts("  info <pid> - Inspect PCB details for a process\n");
    serial_puts("  kill <pid> - Terminate an active process by PID\n");
    serial_puts("  spawn      - Create Alpha, Beta, and Gamma processes\n");
    serial_puts("  run        - Run the Round-Robin scheduler\n");
    serial_puts("  demo       - Spawn Alpha, Beta, Gamma and run scheduler\n");
    serial_puts("  clear      - Clear the terminal screen\n\n");
}

void kmain(void) {
    char input[MAX_INPUT];
    int pos = 0;

    serial_init();
    serial_puts("\n========================================\n");
    serial_puts("    kacchiOS - Minimal Baremetal OS\n");
    serial_puts("========================================\n");
    serial_puts("Roll Group: 32, 55, 56, 57, 58, 59\n");
    serial_puts("Kernel End Address: ");
    serial_put_hex((uint32_t)__kernel_end);
    serial_puts("\n\n");

    memory_init();
    process_init();
    scheduler_init();

    serial_puts("Type 'help' for commands, or 'demo' to run Alpha/Beta/Gamma.\n\n");

    while (1) {
        serial_puts("kacchiOS> ");
        pos = 0;
        while (1) {
            char c = serial_getc();
            if (c == '\r' || c == '\n') {
                input[pos] = '\0';
                serial_puts("\n");
                break;
            } else if ((c == '\b' || c == 0x7F) && pos > 0) {
                pos--;
                serial_puts("\b \b");
            } else if (c >= 32 && c < 127 && pos < MAX_INPUT - 1) {
                input[pos++] = c;
                serial_putc(c);
            }
        }

        if (pos == 0) continue;

        if (strcmp(input, "help") == 0) {
            print_help();
        } else if (strcmp(input, "mem") == 0) {
            memory_dump();
        } else if (strcmp(input, "ps") == 0) {
            process_dump();
        } else if (strcmp(input, "utils") == 0) {
            process_utils_demo();
        } else if (starts_with_cmd(input, "info")) {
            int pid = parse_pid(input + 4);
            if (pid < 0) serial_puts("Usage: info <pid>\n");
            else process_print_info((uint32_t)pid);
        } else if (starts_with_cmd(input, "kill")) {
            int pid = parse_pid(input + 4);
            if (pid < 0) serial_puts("Usage: kill <pid>\n");
            else process_terminate((uint32_t)pid);
        } else if (strcmp(input, "spawn") == 0) {
            process_create(process_alpha, "Alpha");
            process_create(process_beta, "Beta");
            process_create(process_gamma, "Gamma");
        } else if (strcmp(input, "run") == 0) {
            scheduler_run();
        } else if (strcmp(input, "demo") == 0) {
            process_create(process_alpha, "Alpha");
            process_create(process_beta, "Beta");
            process_create(process_gamma, "Gamma");
            process_dump();
            scheduler_run();
            process_dump();
        } else if (strcmp(input, "clear") == 0) {
            serial_puts("\033[2J\033[H");
        } else {
            serial_puts("Unknown command: ");
            serial_puts(input);
            serial_puts("\nType 'help' for available commands.\n");
        }
    }
}
