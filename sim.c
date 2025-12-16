#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "sim.h"

// ----------------------------------------------------------------------
// Immediate Extraction Helpers
// ----------------------------------------------------------------------

static int32_t i_imm(uint32_t raw) {
    // I-type: imm[11:0] = inst[31:20]
    return (int32_t)raw >> 20;
}

static int32_t s_imm(uint32_t raw) {
    // S-type: imm[11:5]=inst[31:25], imm[4:0]=inst[11:7]
    uint32_t imm = ((raw >> 25) & 0x7F) << 5 | ((raw >> 7) & 0x1F);
    // Sign extend 12-bit to 32-bit
    return (int32_t)(imm << 20) >> 20;
}

static int32_t b_imm(uint32_t raw) {
    // B-type: imm[12]=inst[31], imm[10:5]=inst[30:25], imm[4:1]=inst[11:8], imm[11]=inst[7]
    uint32_t imm = ((raw >> 31) & 0x1) << 12 |
                   ((raw >> 7) & 0x1) << 11 |
                   ((raw >> 25) & 0x3F) << 5 |
                   ((raw >> 8) & 0xF) << 1;
    // Sign extend 13-bit (bit 0 is 0)
    return (int32_t)(imm << 19) >> 19;
}

static int32_t u_imm(uint32_t raw) {
    // U-type: imm[31:12] = inst[31:12]
    return raw & 0xFFFFF000;
}

static int32_t j_imm(uint32_t raw) {
    // J-type: imm[20]=inst[31], imm[19:12]=inst[19:12], imm[11]=inst[20], imm[10:1]=inst[30:21]
    uint32_t imm = ((raw >> 31) & 0x1) << 20 |
                   ((raw >> 12) & 0xFF) << 12 |
                   ((raw >> 20) & 0x1) << 11 |
                   ((raw >> 21) & 0x3FF) << 1;
    // Sign extend 21-bit
    return (int32_t)(imm << 11) >> 11;
}

// ----------------------------------------------------------------------
// Instruction Decode
// ----------------------------------------------------------------------

void cpu_decode(uint32_t raw, insn_t *inst) {
    inst->opcode = raw & 0x7F;
    inst->rd     = (raw >> 7) & 0x1F;
    inst->funct3 = (raw >> 12) & 0x7;
    inst->rs1    = (raw >> 15) & 0x1F;
    inst->rs2    = (raw >> 20) & 0x1F;
    inst->funct7 = (raw >> 25) & 0x7F;
}

// ----------------------------------------------------------------------
// Instruction Execute
// ----------------------------------------------------------------------

void cpu_execute(cpu_t *cpu, uint32_t raw, const insn_t *inst) {
    // Default next PC
    uint32_t next_pc = cpu->pc + 4;
    
    // Register write check (x0 is always 0)
    uint32_t rd = inst->rd;
    int write_rd = (rd != 0);

    // Read registers
    uint32_t r1 = cpu->regs[inst->rs1];
    uint32_t r2 = cpu->regs[inst->rs2];
    uint32_t result = 0;

    switch (inst->opcode) {
        case LUI: // U-Type
            if (write_rd) cpu->regs[rd] = u_imm(raw);
            break;

        case AUIPC: // U-Type
            if (write_rd) cpu->regs[rd] = cpu->pc + u_imm(raw);
            break;

        case JAL: // J-Type
            if (write_rd) cpu->regs[rd] = cpu->pc + 4;
            next_pc = cpu->pc + j_imm(raw);
            break;

        case JALR: // I-Type
            if (write_rd) cpu->regs[rd] = cpu->pc + 4;
            next_pc = (r1 + i_imm(raw)) & ~1;
            break;

        case BRANCH: { // B-Type
            int take = 0;
            switch (inst->funct3) {
                case BEQ3:  take = (r1 == r2); break;
                case BNE3:  take = (r1 != r2); break;
                case BLT3:  take = ((int32_t)r1 < (int32_t)r2); break;
                case BGE3:  take = ((int32_t)r1 >= (int32_t)r2); break;
                case BLTU3: take = (r1 < r2); break;
                case BGEU3: take = (r1 >= r2); break;
                default: fprintf(stderr, "Unknown BRANCH funct3: %x\n", inst->funct3); exit(1);
            }
            if (take) next_pc = cpu->pc + b_imm(raw);
            break;
        }

        case LOAD: { // I-Type
            uint32_t addr = r1 + i_imm(raw);
            switch (inst->funct3) {
                case LB3:  result = (int8_t)ram_load8(cpu->ram, addr); break;
                case LH3:  result = (int16_t)ram_load16(cpu->ram, addr); break;
                case LW3:  result = ram_load32(cpu->ram, addr); break;
                case LBU3: result = ram_load8(cpu->ram, addr); break;
                case LHU3: result = ram_load16(cpu->ram, addr); break;
                default: fprintf(stderr, "Unknown LOAD funct3: %x\n", inst->funct3); exit(1);
            }
            if (write_rd) cpu->regs[rd] = result;
            break;
        }

        case STORE: { // S-Type
            uint32_t addr = r1 + s_imm(raw);
            switch (inst->funct3) {
                case SB3: ram_store8(cpu->ram, addr, r2); break;
                case SH3: ram_store16(cpu->ram, addr, r2); break;
                case SW3: ram_store32(cpu->ram, addr, r2); break;
                default: fprintf(stderr, "Unknown STORE funct3: %x\n", inst->funct3); exit(1);
            }
            break;
        }

        case OP_IMM: { // I-Type
            int32_t imm = i_imm(raw);
            switch (inst->funct3) {
                case ADDI3:  result = r1 + imm; break;
                case SLTI3:  result = ((int32_t)r1 < imm) ? 1 : 0; break;
                case SLTIU3: result = (r1 < (uint32_t)imm) ? 1 : 0; break;
                case XORI3:  result = r1 ^ imm; break;
                case ORI3:   result = r1 | imm; break;
                case ANDI3:  result = r1 & imm; break;
                case SLLI3:  result = r1 << (imm & 0x1F); break;
                case SRI3:
                    if (inst->funct7 == SRLI7) result = r1 >> (imm & 0x1F);
                    else result = (int32_t)r1 >> (imm & 0x1F); // SRAI
                    break;
                default: fprintf(stderr, "Unknown OP_IMM funct3: %x\n", inst->funct3); exit(1);
            }
            if (write_rd) cpu->regs[rd] = result;
            break;
        }

        case OP: { // R-Type
            switch (inst->funct3) {
                case ADDSUB3:
                    if (inst->funct7 == SUB7) result = r1 - r2;
                    else result = r1 + r2; // ADD
                    break;
                case SLL3:  result = r1 << (r2 & 0x1F); break;
                case SLT3:  result = ((int32_t)r1 < (int32_t)r2) ? 1 : 0; break;
                case SLTU3: result = (r1 < r2) ? 1 : 0; break;
                case XOR3:  result = r1 ^ r2; break;
                case SR3:
                    if (inst->funct7 == SRA7) result = (int32_t)r1 >> (r2 & 0x1F);
                    else result = r1 >> (r2 & 0x1F); // SRL
                    break;
                case OR3:   result = r1 | r2; break;
                case AND3:  result = r1 & r2; break;
                default: fprintf(stderr, "Unknown OP funct3: %x\n", inst->funct3); exit(1);
            }
            if (write_rd) cpu->regs[rd] = result;
            break;
        }

        case ECALL:
            // Delegate to the syscall handler defined elsewhere
            ecall_handler(cpu);
            break;

        default:
            fprintf(stderr, "Unknown Opcode: %x at PC %x\n", inst->opcode, cpu->pc);
            exit(1);
    }

    // Update PC
    cpu->pc = next_pc;
}