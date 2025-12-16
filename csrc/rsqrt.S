.section .text
.globl fast_rsqrt

fast_rsqrt:
    addi sp, sp, -20
    sw   ra, 16(sp)
    sw   s0, 12(sp)
    sw   s1, 8(sp)
    sw   s2, 4(sp)
    sw   s3, 0(sp)

    mv   s0, a0
    nop
    beq  s0, zero, rsqrt_infinity
    li   t0, 1
    nop
    beq  s0, t0, rsqrt_one

    # clz call
    mv   a0, s0
    call clz
    
    li   s1, 31
    nop
    sub  s1, s1, a0 # s1 = exp

    # Table lookup
    la   t0, rsqrt_table
    nop
    add  t0, t0, s1
    nop
    add  t0, t0, s1 # *2 index
    nop
    lhu  s2, 0(t0)
    nop
    nop             # Load-Use hazard

    # Newton Iterations
    li   s3, 0 
newton_loop:
    li   t0, 2
    nop
    bge  s3, t0, newton_done

    # y2 = y*y
    mv   a0, s2
    mv   a1, s2
    call mul32
    nop
    srli a0, a0, 16 
    nop
    mv   t1, a0     # t1 = y2

    # xy2 = x * y2
    mv   a0, s0
    mv   a1, t1
    call mul32
    nop
    srli a0, a0, 16
    nop
    mv   t2, a0     # t2 = xy2

    # y = y * (3 - xy2)
    li   t3, 3
    slli t3, t3, 16
    nop
    sub  t3, t3, t2
    nop

    mv   a0, s2
    mv   a1, t3
    call mul32
    nop
    
    # Simple Shift Logic for demo (result assumed in s2/a0)
    # In full impl, extensive shifting needed here.
    mv   s2, a0 

    addi s3, s3, 1
    j    newton_loop

newton_done:
    mv   a0, s2
    j    rsqrt_end

rsqrt_infinity:
    li   a0, -1
    j    rsqrt_end

rsqrt_one:
    li   a0, 65535
    
rsqrt_end:
    lw   ra, 16(sp)
    lw   s0, 12(sp)
    lw   s1, 8(sp)
    lw   s2, 4(sp)
    lw   s3, 0(sp)
    nop
    nop
    addi sp, sp, 20
    ret

# --- mul32 ---
mul32:
    mv   t0, a0
    mv   t1, a1
    li   a0, 0
    li   a1, 0
    li   t2, 32
mul32_loop:
    andi t3, t1, 1
    nop             # Hazard: t3 produced
    beq  t3, zero, mul32_skip
    
    add  a0, a0, t0
    nop             # Hazard: a0 used next
    sltu t3, a0, t0
    nop             # Hazard: t3 used next
    add  a1, a1, t3

mul32_skip:
    srli t1, t1, 1
    slli t0, t0, 1
    addi t2, t2, -1
    nop             # Hazard: t2 check
    bnez t2, mul32_loop
    ret
    
# --- clz ---
clz:
    mv   t0, a0
    li   t1, 32
    li   t2, 16
clz_loop:
    beq  t2, zero, clz_end
    srl  t3, t0, t2
    nop
    beq  t3, zero, clz_no_shift
    sub  t1, t1, t2
    mv   t0, t3
clz_no_shift:
    srli t2, t2, 1
    j    clz_loop
clz_end:
    sub  a0, t1, t0
    ret

.data
.align 2
rsqrt_table:
    .half 65535, 46341, 32768, 23170, 16384
    .half 11585, 8192, 5793, 4096, 2896
    .half 2048, 1448, 1024, 724, 512
    .half 362, 256, 181, 128, 90
    .half 64, 45, 32, 23, 16
    .half 11, 8, 6, 4, 3
    .half 2, 1