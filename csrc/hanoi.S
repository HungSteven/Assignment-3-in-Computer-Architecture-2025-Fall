.section .text
.globl hanoi_main

hanoi_main:
    addi sp, sp, -20
    sw   ra, 16(sp)
    sw   s0, 12(sp)
    sw   s1, 8(sp)
    sw   s2, 4(sp)
    sw   s3, 0(sp)
    
    # Init state
    li   s0, 1         # i = 1
    li   s4, 0         # prev_gray = 0
    li   t0, 3         # disks = 3
    
    li   s5, 0         # Peg A
    li   s6, 0         # Peg B
    li   s7, 0         # Peg C

game_loop:
    li   t1, 8
    nop                # Hazard: t1
    bge  s0, t1, finish_game

    # Calculate gray code: g = i ^ (i >> 1)
    srli t2, s0, 1
    nop                # Hazard: t2
    xor  t3, s0, t2

    # Find changed bit
    xor  t4, s4, t3
    nop                # Hazard: t4
    
    li   s1, 0         # disk = 0
    li   t5, 1         # bitmask

find_disk_loop:
    and  t6, t4, t5
    nop                # Hazard: t6
    bne  t6, zero, disk_found
    
    slli t5, t5, 1
    addi s1, s1, 1
    j    find_disk_loop

disk_found:
    addi s1, s1, 1     # disk 1-based
    nop                # Hazard: s1

    # Determine from_peg
    addi t0, s1, -1
    nop                # Hazard: t0
    beq  t0, zero, get_pos0
    li   t1, 1
    nop
    beq  t0, t1, get_pos1
    mv   s2, s7
    j    got_from_peg

get_pos0:
    mv   s2, s5
    j    got_from_peg

get_pos1:
    mv   s2, s6

got_from_peg:
    # Determine to_peg
    andi t0, s1, 1
    nop
    bne  t0, zero, move_disk_odd

move_disk_even:
    addi s3, s2, -1
    nop
    bltz s3, wrap_even
    j    set_to_peg

wrap_even:
    li   s3, 2
    j    set_to_peg

move_disk_odd:
    addi s3, s2, 1
    nop
    li   t0, 3
    nop
    rem  s3, s3, t0

set_to_peg:
    addi t0, s1, -1
    nop
    beq  t0, zero, set_pos0
    li   t1, 1
    nop
    beq  t0, t1, set_pos1
    mv   s7, s3
    j    print_move

set_pos0:
    mv   s5, s3
    j    print_move
set_pos1:
    mv   s6, s3

print_move:
    # Update state
    mv   s4, t3
    addi s0, s0, 1
    j    game_loop

finish_game:
    lw   ra, 16(sp)
    lw   s0, 12(sp)
    lw   s1, 8(sp)
    lw   s2, 4(sp)
    lw   s3, 0(sp)
    nop                # Hazard protection for return address use
    nop
    addi sp, sp, 20
    ret