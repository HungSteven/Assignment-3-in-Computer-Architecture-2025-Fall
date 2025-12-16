#ifndef SIM_H
#define SIM_H

#include <stdint.h>
#include <stdbool.h>

// ----------------------------------------------------------------------
// RISC-V Instruction Encodings (RV32I)
// ----------------------------------------------------------------------

// Opcodes
#define LUI       0x37
#define AUIPC     0x17
#define JAL       0x6F
#define JALR      0x67
#define BRANCH    0x63
#define LOAD      0x03
#define STORE     0x23
#define OP_IMM    0x13
#define OP        0x33
#define ECALL     0x73  // SYSTEM instruction

// Funct3: Branch
#define BEQ3      0x0
#define BNE3      0x1
#define BLT3      0x4
#define BGE3      0x5
#define BLTU3     0x6
#define BGEU3     0x7

// Funct3: Load
#define LB3       0x0
#define LH3       0x1
#define LW3       0x2
#define LBU3      0x4
#define LHU3      0x5

// Funct3: Store
#define SB3       0x0
#define SH3       0x1
#define SW3       0x2

// Funct3: ALU Immediate (OP_IMM)
#define ADDI3     0x0
#define SLLI3     0x1
#define SLTI3     0x2
#define SLTIU3    0x3
#define XORI3     0x4
#define SRI3      0x5  // SRLI & SRAI share this
#define ORI3      0x6
#define ANDI3     0x7

// Funct3: ALU Register (OP)
#define ADDSUB3   0x0  // ADD & SUB share this
#define SLL3      0x1
#define SLT3      0x2
#define SLTU3     0x3
#define XOR3      0x4
#define SR3       0x5  // SRL & SRA share this
#define OR3       0x6
#define AND3      0x7

// Funct7
#define ADD7      0x00
#define SUB7      0x20
#define SRL7      0x00 // Also SRLI7
#define SRA7      0x20 // Also SRAI7
#define SRLI7     0x00
#define SRAI7     0x20

// ----------------------------------------------------------------------
// Data Structures
// ----------------------------------------------------------------------

// Forward declaration for RAM structure
typedef struct ram ram_t;

// CPU State
typedef struct {
    uint32_t pc;        // Program Counter
    uint32_t regs[32];  // General Purpose Registers (x0-x31)
    ram_t *ram;         // Pointer to system memory
} cpu_t;

// Decoded Instruction
typedef struct {
    uint32_t opcode;
    uint32_t rd;
    uint32_t rs1;
    uint32_t rs2;
    uint32_t funct3;
    uint32_t funct7;
} insn_t;

// ----------------------------------------------------------------------
// Function Prototypes
// ----------------------------------------------------------------------

// Core Simulator Functions
void cpu_decode(uint32_t raw, insn_t *inst);
void cpu_execute(cpu_t *cpu, uint32_t raw, const insn_t *inst);

// System Helpers
void ecall_handler(cpu_t *cpu);
void fatal(const char *fmt, ...);

// Memory Access API
uint8_t  ram_load8(ram_t *ram, uint32_t addr);
uint16_t ram_load16(ram_t *ram, uint32_t addr);
uint32_t ram_load32(ram_t *ram, uint32_t addr);

void ram_store8(ram_t *ram, uint32_t addr, uint8_t value);
void ram_store16(ram_t *ram, uint32_t addr, uint16_t value);
void ram_store32(ram_t *ram, uint32_t addr, uint32_t value);

#endif // SIM_H