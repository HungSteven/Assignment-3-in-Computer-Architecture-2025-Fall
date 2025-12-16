# Homework 3: Your Own RISC-V CPU

This project implements a functional Instruction Set Simulator (ISS) for the RISC-V RV32I architecture in C. Unlike previous assignments where we used an existing emulator, this project builds the entire system from scratch, including the CPU core, memory model, and system call interface.

Additionally, the project includes RISC-V assembly programs manually optimized to execute correctly on a simplified 3-stage pipelined CPU lacking hardware hazard handling.

## Project Overview

### 1. The Simulator System
The simulator is composed of several modules:
*   **`sim.c` (CPU Core)**: Handles instruction decoding, immediate extraction, and execution logic (ALU, Branch, Load/Store).
*   **`ram.c` (Memory)**: Simulates a 64KB RAM starting at `0x80000000`. Handles byte/half-word/word reads and writes.
*   **`utils.c` (System Interface)**: Implements `ecall` handling (simulating syscalls like `exit` and `write`) and error reporting.
*   **`main.c` (Entry Point)**: Initializes the system, loads the binary program into RAM, and runs the Fetch-Decode-Execute loop.

### 2. Pipelined Assembly Adaptation
The assembly programs in `csrc/` (`hanoi.S` and `rsqrt.S`) have been modified to support a **3-stage pipelined CPU** (Fetch $\to$ Decode $\to$ Execute) under specific constraints:
*   **No Data Forwarding**: ALU results are not forwarded to the Decode stage.
*   **No Hardware Interlocking**: The pipeline does not stall on hazards.

**Solution**: `nop` instructions are manually inserted between producer and consumer instructions to resolve **Read-After-Write (RAW)** hazards.

## Directory Structure

```text
.
├── sim.c           # Core CPU logic
├── sim.h           # Shared definitions (Opcodes, Structs)
├── ram.c           # Memory simulation
├── utils.c         # Syscalls and error handling
├── main.c          # Main loop and binary loader
├── csrc/
│   ├── hanoi.S     # Pipeline-optimized Hanoi
│   └── rsqrt.S     # Pipeline-optimized Fast Inverse Square Root
└── README.md       # Project documentation
```

## Compilation & Usage

### 1. Building the Simulator
Compile all C source files together:

```bash
gcc -o sim sim.c ram.c utils.c main.c -I. -Wall -Wextra
```

### 2. Preparing the Assembly Code
The simulator loads **raw binary** files (flat memory images), not ELF files. You must compile the assembly to ELF and then extract the binary.

**Step A: Compile to ELF** (using standard RISC-V toolchain)
```bash
riscv-none-elf-gcc -march=rv32i -mabi=ilp32 -nostdlib -T linker.ld -o hanoi.elf csrc/hanoi.S
```
*(Note: Ensure you have the `linker.ld` from Assignment 2, which sets the entry point to `0x80000000`. If you don't use this, the code might be placed at a generic address and the simulator won't find it.)*

**Step B: Convert ELF to Binary**
```bash
riscv-none-elf-objcopy -O binary -S hanoi.elf hanoi.bin
```

### 3. Running the Simulation
Load the binary file into the simulator:

```bash
./sim hanoi.bin
```

## Implementation Details

### Pipeline Hazard Handling Logic
In a simple 3-stage pipeline without forwarding, if Instruction $N$ writes to register $X$, Instruction $N+1$ reads the **old** value of $X$ because the writeback hasn't occurred yet. We solve this by inserting bubbles (`nop`).

**Hazard Example (`mul32` function):**

*Hazardous Code:*
```assembly
add  a0, a0, t0   # Stage 3: Writeback starts
sltu t3, a0, t0   # Stage 2: Read occurs (Old a0!) -> ERROR
```

*Safe Code:*
```assembly
add  a0, a0, t0   # Stage 3: Writeback
nop               # Bubble
sltu t3, a0, t0   # Stage 2: Read occurs (New a0 stable) -> OK
```

### System Calls
The `utils.c` file implements a basic handler for the `ecall` instruction. It supports:
*   **SYS_EXIT (93)**: Terminates the simulation.
*   **SYS_WRITE (64)**: Writes characters to stdout.
*   **Custom Syscalls (100, 101)**: For simplified string/integer printing used in Assignment 2.