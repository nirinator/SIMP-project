# sort.asm - Bubble Sort [cite: 202]
add $s0, $zero, $imm, 16
outer_loop:
sub $s0, $s0, $imm, 1
beq $imm, $s0, $zero, end
add $t0, $zero, $zero, 0
inner_loop:
add $t1, $t0, $imm, 0x100
lw $a0, $t1, $zero, 0
lw $a1, $t1, $imm, 1
ble $imm, $a0, $a1, no_swap
sw $a1, $t1, $zero, 0
sw $a0, $t1, $imm, 1
no_swap:
add $t0, $t0, $imm, 1
blt $imm, $t0, $s0, inner_loop
beq $imm, $zero, $zero, outer_loop
end:
halt $zero, $zero, $zero, 0

# Initial data for sorting (16 elements starting at address 0x100)
.word 0x100 15
.word 0x101 3
.word 0x102 9
.word 0x103 1
.word 0x104 12
.word 0x105 7
.word 0x106 5
.word 0x107 14
.word 0x108 2
.word 0x109 8
.word 0x10A 11
.word 0x10B 6
.word 0x10C 4
.word 0x10D 13
.word 0x10E 10
.word 0x10F 0