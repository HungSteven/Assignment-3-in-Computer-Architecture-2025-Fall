#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sim.h"

// Defined in ram.c, prototypes declared here since ram.c has no header
ram_t *ram_init();
void ram_load_binary(ram_t *ram, const char *filename);
void ram_free(ram_t *ram);

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <program.bin>\n", argv[0]);
        fprintf(stderr, "Note: Input file must be a raw binary (use objcopy to extract from ELF).\n");
        return 1;
    }

    // 1. Initialize Memory
    ram_t *ram = ram_init();

    // 2. Load Binary Program File
    ram_load_binary(ram, argv[1]);

    // 3. Initialize CPU
    cpu_t cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.ram = ram;
    cpu.pc = 0x80000000; // Entry Point
    
    // Initialize Stack Pointer (x2)
    // Stack grows from high address to low address, set at the end of RAM
    // 0x80000000 + 64KB - 4
    cpu.regs[2] = 0x80000000 + (64 * 1024) - 4;

    printf("[System] CPU initialized.\n");
    printf("[System] PC = 0x%08x\n", cpu.pc);
    printf("[System] SP = 0x%08x\n", cpu.regs[2]);
    printf("--------------------------------\n");

    // 4. Main Execution Loop (Fetch-Decode-Execute Loop)
    while (1) {
        // Fetch: Read instruction from memory
        uint32_t raw_inst = ram_load32(ram, cpu.pc);
        
        // Simple Termination Condition: If all zeros are read, treat as end of program or bug
        if (raw_inst == 0x00000000) {
            printf("\n[System] CPU Halted: Reached opcode 0x00000000 (likely end of memory or bug)\n");
            break;
        }

        // Decode: Decode the instruction
        insn_t inst;
        cpu_decode(raw_inst, &inst);
        
        // Execute: Execute instruction (includes updating PC)
        cpu_execute(&cpu, raw_inst, &inst);
        
        // (Optional) Debug trace: uncomment to see execution flow
        // printf("PC: 0x%08x, Inst: 0x%08x\n", cpu.pc, raw_inst);
    }

    // Cleanup resources
    ram_free(ram);
    return 0;
}