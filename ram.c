#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "sim.h"

// Define memory size: 64KB
#define RAM_SIZE (64 * 1024)

// Base address of the program (Must match the linker script 'linker.ld')
#define RAM_BASE 0x80000000

// Memory structure definition
struct ram {
    uint8_t data[RAM_SIZE];
};

// Initialize memory
ram_t *ram_init() {
    ram_t *ram = (ram_t *)malloc(sizeof(ram_t));
    if (!ram) {
        fprintf(stderr, "Error: Out of memory\n");
        exit(1);
    }
    // Zero out the memory
    memset(ram->data, 0, RAM_SIZE);
    return ram;
}

// Free memory resources
void ram_free(ram_t *ram) {
    if (ram) free(ram);
}

// Internal helper: Check address validity and calculate offset
static uint32_t get_offset(uint32_t addr) {
    if (addr < RAM_BASE || addr >= (RAM_BASE + RAM_SIZE)) {
        // For simplicity, directly report error and exit on invalid access
        fprintf(stderr, "Error: Memory access violation at 0x%08x\n", addr);
        exit(1);
    }
    return addr - RAM_BASE;
}

// --- Load Functions ---

uint8_t ram_load8(ram_t *ram, uint32_t addr) {
    uint32_t offset = get_offset(addr);
    return ram->data[offset];
}

uint16_t ram_load16(ram_t *ram, uint32_t addr) {
    uint32_t offset = get_offset(addr);
    // Direct cast reading (Assuming Host is Little Endian, matching RISC-V)
    return *(uint16_t *)&ram->data[offset];
}

uint32_t ram_load32(ram_t *ram, uint32_t addr) {
    uint32_t offset = get_offset(addr);
    return *(uint32_t *)&ram->data[offset];
}

// --- Store Functions ---

void ram_store8(ram_t *ram, uint32_t addr, uint8_t value) {
    uint32_t offset = get_offset(addr);
    ram->data[offset] = value;
}

void ram_store16(ram_t *ram, uint32_t addr, uint16_t value) {
    uint32_t offset = get_offset(addr);
    *(uint16_t *)&ram->data[offset] = value;
}

void ram_store32(ram_t *ram, uint32_t addr, uint32_t value) {
    uint32_t offset = get_offset(addr);
    *(uint32_t *)&ram->data[offset] = value;
}

// Load binary program code from file into the beginning of memory
void ram_load_binary(ram_t *ram, const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) {
        fprintf(stderr, "Error: Could not open file %s\n", filename);
        exit(1);
    }
    
    // Read file content directly into ram->data
    size_t n = fread(ram->data, 1, RAM_SIZE, f);
    printf("[System] Loaded %lu bytes from '%s' to address 0x%08x\n", n, filename, RAM_BASE);
    fclose(f);
}