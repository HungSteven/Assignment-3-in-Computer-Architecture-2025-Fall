#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "sim.h"

// Error handling: Print message and terminate program
void fatal(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    fprintf(stderr, "FATAL: ");
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");
    va_end(args);
    exit(1);
}

// Simulate RISC-V ecall instruction
// Decides which system call to execute based on register a7 (x17)
void ecall_handler(cpu_t *cpu) {
    uint32_t syscall_num = cpu->regs[17]; // a7
    uint32_t a0 = cpu->regs[10];          // a0 (argument 1)
    
    switch (syscall_num) {
        // --- Standard Linux Syscalls ---
        case 93: // SYS_EXIT (exit)
            printf("\n[System] Program exited with code: %d\n", (int)a0);
            exit(a0);
            break;
            
        case 64: // SYS_WRITE (write)
        {
            // a0: fd, a1: buffer, a2: length
            // Simplified: Ignore fd, write everything to stdout
            uint32_t ptr = cpu->regs[11]; // a1
            uint32_t len = cpu->regs[12]; // a2
            for (uint32_t i = 0; i < len; i++) {
                char c = ram_load8(cpu->ram, ptr + i);
                putchar(c);
            }
            // Return number of bytes written
            cpu->regs[10] = len; 
            break;
        }
        
        // --- Custom Syscalls for Assignment 2 ---
        
        case 100: // print_str (a0 = address of string)
        {
            uint32_t ptr = a0;
            char c;
            while ((c = ram_load8(cpu->ram, ptr++)) != 0) {
                putchar(c);
            }
            break;
        }
        
        case 101: // print_int (a0 = integer value)
            printf("%d", (int)a0);
            break;
            
        case 11: // print_char (a0 = char value)
            putchar((char)a0);
            break;

        default:
            printf("Unknown syscall number: %d\n", syscall_num);
            break;
    }
}