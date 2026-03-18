# binom.asm
add $sp, $zero, $imm, 4095
lw $a0, $imm, $zero, 0x100
lw $a1, $imm, $zero, 0x101
jal $ra, $imm, $zero, binom
sw $v0, $imm, $zero, 0x102
halt $zero, $zero, $zero, 0
binom:
sub $sp, $sp, $imm, 4
sw $ra, $sp, $imm, 0
sw $s0, $sp, $imm, 1
sw $s1, $sp, $imm, 2
sw $s2, $sp, $imm, 3
beq $imm, $a1, $zero, base_case
beq $imm, $a0, $a1, base_case
add $s0, $a0, $zero, 0
add $s1, $a1, $zero, 0
sub $a0, $s0, $imm, 1
sub $a1, $s1, $imm, 1
jal $ra, $imm, $zero, binom
add $s2, $v0, $zero, 0
sub $a0, $s0, $imm, 1
add $a1, $s1, $zero, 0
jal $ra, $imm, $zero, binom
add $v0, $v0, $s2, 0
beq $imm, $zero, $zero, exit
base_case:
add $v0, $zero, $imm, 1
exit:
lw $ra, $sp, $imm, 0
lw $s0, $sp, $imm, 1
lw $s1, $sp, $imm, 2
lw $s2, $sp, $imm, 3
add $sp, $sp, $imm, 4
beq $ra, $zero, $zero, 0

# נתוני קלט עבור binom(5, 3)
.word 0x100 5
.word 0x101 3