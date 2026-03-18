# disktest.asm (SIMP)
# Sum disk sectors 0..7 word-wise (128 words each) into sector 8
# Uses IRQ1 completion (disk) rather than polling diskstatus.

# Memory map (word addresses)
# 0x200..0x27F : accumulator (128 words)
# 0x300..0x37F : sector DMA buffer (128 words)
# 0x380        : irq_done flag (0/1)

        add $s0, $zero, $zero, 0        # s0 = current sector (0..7)
        add $s1, $zero, $imm, 0x200     # s1 = accumulator base
        add $s2, $zero, $imm, 128       # s2 = words per sector
        add $a0, $zero, $imm, 0x300     # a0 = disk DMA buffer base
        add $a1, $zero, $imm, 0x380     # a1 = &irq_done flag (address)

# -----------------------------
# Enable IRQ1 and set handler
# -----------------------------
        add $t0, $zero, $imm, 1
        out $t0, $zero, $imm, 1         # IO[1] irq1enable = 1
        add $t0, $zero, $imm, irq_handler
        out $t0, $zero, $imm, 6         # IO[6] irqhandler = irq_handler

# -----------------------------
# Clear irq_done flag = 0
# -----------------------------
        sw  $zero, $a1, $zero, 0        # MEM[0x380] = 0

# -----------------------------
# Zero accumulator (128 words)
# -----------------------------
        add $t0, $zero, $zero, 0        # i = 0
zero_acc:
        sw  $zero, $s1, $t0, 0          # MEM[0x200+i] = 0
        add $t0, $t0, $imm, 1           # i++
        blt $imm, $t0, $s2, zero_acc    # if i < 128 goto zero_acc

# =========================================================
# Main loop: for sector = 0..7
#   - issue disk read (DMA to 0x300)
#   - wait for IRQ1 -> irq_done flag
#   - add DMA buffer into accumulator
# =========================================================
sector_loop:
        # --- issue READ for sector s0 into buffer 0x300 ---
        out $s0, $zero, $imm, 15        # IO[15] disksector = s0
        out $a0, $zero, $imm, 16        # IO[16] diskbuffer = 0x300
        add $t0, $zero, $imm, 1
        out $t0, $zero, $imm, 14        # IO[14] diskcmd = 1 (read)

        # --- wait for IRQ1 completion (irq_done == 1) ---
wait_read_irq:
        lw  $t1, $a1, $zero, 0          # t1 = MEM[0x380]
        beq $imm, $t1, $zero, wait_read_irq  # if t1 == 0 keep waiting
        sw  $zero, $a1, $zero, 0        # clear irq_done = 0

        # --- add 128 words: acc[i] += buf[i] ---
        add $t0, $zero, $zero, 0        # i = 0
add_words:
        lw  $t1, $s1, $t0, 0            # t1 = acc[i]
        lw  $t2, $a0, $t0, 0            # t2 = buf[i]
        add $t1, $t1, $t2, 0            # t1 = t1 + t2
        sw  $t1, $s1, $t0, 0            # acc[i] = t1
        add $t0, $t0, $imm, 1           # i++
        blt $imm, $t0, $s2, add_words   # if i < 128 goto add_words

        # --- next sector ---
        add $s0, $s0, $imm, 1           # sector++
        add $t0, $zero, $imm, 8
        blt $imm, $s0, $t0, sector_loop # if sector < 8 goto sector_loop

# =========================================================
# Write accumulator buffer (0x200) to sector 8
# =========================================================
        add $t0, $zero, $imm, 8
        out $t0, $zero, $imm, 15        # IO[15] disksector = 8
        out $s1, $zero, $imm, 16        # IO[16] diskbuffer = 0x200
        add $t0, $zero, $imm, 2
        out $t0, $zero, $imm, 14        # IO[14] diskcmd = 2 (write)

# wait for final write IRQ
wait_write_irq:
        lw  $t1, $a1, $zero, 0
        beq $imm, $t1, $zero, wait_write_irq
        sw  $zero, $a1, $zero, 0        # clear irq_done

        halt $zero, $zero, $zero, 0

# =========================================================
# IRQ1 handler (disk done)
# - set irq_done flag = 1
# - clear irq1status
# - return from interrupt
# Uses $a2, $a3 as scratch registers (not used by main loop)
# =========================================================
irq_handler:
        # irq_done = 1: write value 1 to MEM[0x380]
        add $a2, $zero, $imm, 1
        add $a3, $zero, $imm, 0x380
        sw  $a2, $a3, $zero, 0

        # clear irq1status (IO[4]) by writing 0
        out $zero, $zero, $imm, 4

        reti $zero, $zero, $zero, 0
