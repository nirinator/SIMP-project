#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Constants 
#define MEM_SIZE 4096
#define NUM_REGS 16
#define IO_REGS_COUNT 23
#define DISK_SECTORS 128
#define SECTOR_SIZE 128
#define MONITOR_DIM 256

// Globals
int MEM[MEM_SIZE] = { 0 };
int R[NUM_REGS] = { 0 };
int IORegs[IO_REGS_COUNT] = { 0 };
int Disk[DISK_SECTORS][SECTOR_SIZE] = { 0 };
unsigned char Monitor[MONITOR_DIM * MONITOR_DIM] = { 0 };

int PC = 0;
int cycles = 0;
int in_handler = 0; // In interrupt handler flag 
int disk_timer = 0; // Disk busy timer (1024 cycles) 
int irq2_timeline[10000];
int irq2_count = 0;

// Sign extend 20-bit to 32-bit 
int sign_extend_20(int val) {
	if (val & 0x80000) return val | 0xFFF00000;
	return val & 0xFFFFF;
}

const char* io_names[] = {
	"irq0enable", "irq1enable", "irq2enable", "irq0status", "irq1status", "irq2status",
	"irqhandler", "irqreturn", "clks", "leds", "display7seg", "timerenable",
	"timercurrent", "timermax", "diskcmd", "disksector", "diskbuffer", "diskstatus",
	"reserved", "reserved", "monitoraddr", "monitordata", "monitorcmd"
};

int main(int argc, char* argv[]) {
	if (argc < 14) return 1;

	// Open files
	FILE* f_memin = fopen(argv[1], "r");
	FILE* f_diskin = fopen(argv[2], "r");
	FILE* f_irq2in = fopen(argv[3], "r");
	FILE* f_memout = fopen(argv[4], "w");
	FILE* f_regout = fopen(argv[5], "w");
	FILE* f_trace = fopen(argv[6], "w");
	FILE* f_hwtrace = fopen(argv[7], "w");
	FILE* f_cycles = fopen(argv[8], "w");
	FILE* f_leds = fopen(argv[9], "w");
	FILE* f_display = fopen(argv[10], "w");
	FILE* f_diskout = fopen(argv[11], "w");
	FILE* f_mon_txt = fopen(argv[12], "w");
	FILE* f_mon_yuv = fopen(argv[13], "wb");

	// Load memory and disk
	char line[100];
	int i = 0;
	if (f_memin) {
		while (fgets(line, sizeof(line), f_memin) && i < MEM_SIZE)
			MEM[i++] = strtol(line, NULL, 16);
		fclose(f_memin);
	}
	i = 0;
	if (f_diskin) {
		while (fgets(line, sizeof(line), f_diskin) && i < DISK_SECTORS * SECTOR_SIZE) {
			Disk[i / SECTOR_SIZE][i % SECTOR_SIZE] = strtol(line, NULL, 16);
			i++;
		}
		fclose(f_diskin);
	}
	if (f_irq2in) {
		while (fgets(line, sizeof(line), f_irq2in))
			irq2_timeline[irq2_count++] = atoi(line);
		fclose(f_irq2in);
	}

	int halt = 0;
	while (!halt) {
		//  Interrupt Check 
		for (int j = 0; j < irq2_count; j++) if (irq2_timeline[j] == cycles) IORegs[5] = 1;

		int irq = (IORegs[0] & IORegs[3]) | (IORegs[1] & IORegs[4]) | (IORegs[2] & IORegs[5]);
		if (irq && !in_handler) {
			in_handler = 1;
			IORegs[7] = PC; // irqreturn
			PC = IORegs[6] & 0xFFF; // irqhandler
		}

		//  Fetch & Decode 
		int inst = MEM[PC & 0xFFF];
		int opcode = (inst >> 12) & 0xFF;
		int rd = (inst >> 8) & 0xF;
		int rs = (inst >> 4) & 0xF;
		int rt = inst & 0xF;

		// Trace 
		fprintf(f_trace, "%03X %05X ", PC & 0xFFF, inst & 0xFFFFF);
		for (int r = 0; r < NUM_REGS; r++) fprintf(f_trace, "%08X%c", R[r], (r == 15) ? '\n' : ' ');

		PC++;
		if (rd == 1 || rs == 1 || rt == 1) { // $imm handling
			R[1] = sign_extend_20(MEM[PC & 0xFFF]);
			PC++;
		}

		//  Execute
		switch (opcode) {
		case 0: R[rd] = R[rs] + R[rt]; break; // add
		case 1: R[rd] = R[rs] - R[rt]; break; // sub
		case 2: R[rd] = R[rs] * R[rt]; break; // mul
		case 3: R[rd] = R[rs] & R[rt]; break; // and
		case 4: R[rd] = R[rs] | R[rt]; break; // or
		case 5: R[rd] = R[rs] ^ R[rt]; break; // xor
		case 6: R[rd] = R[rs] << R[rt]; break; // sll
		case 7: R[rd] = R[rs] >> R[rt]; break; // sra
		case 8: R[rd] = (unsigned int)R[rs] >> R[rt]; break; // srl
		case 9:  if (R[rs] == R[rt]) PC = R[rd] & 0xFFF; break; // beq
		case 10: if (R[rs] != R[rt]) PC = R[rd] & 0xFFF; break; // bne
		case 11: if (R[rs] < R[rt])  PC = R[rd] & 0xFFF; break; // blt
		case 12: if (R[rs] > R[rt])  PC = R[rd] & 0xFFF; break; // bgt
		case 13: if (R[rs] <= R[rt]) PC = R[rd] & 0xFFF; break; // ble
		case 14: if (R[rs] >= R[rt]) PC = R[rd] & 0xFFF; break; // bge
		case 15: R[rd] = PC; PC = R[rs] & 0xFFF; break; // jal
		case 16: R[rd] = sign_extend_20(MEM[(R[rs] + R[rt]) & 0xFFF]); break; // lw
		case 17: MEM[(R[rs] + R[rt]) & 0xFFF] = R[rd] & 0xFFFFF; break; // sw
		case 18: PC = IORegs[7] & 0xFFF; in_handler = 0; break; // reti
		case 19: { // in
			int addr = (R[rs] + R[rt]) % IO_REGS_COUNT;
			R[rd] = IORegs[addr];
			fprintf(f_hwtrace, "%d READ %s %08X\n", cycles, io_names[addr], R[rd]);
			break;
		}
		case 20: { // out
			int addr = (R[rs] + R[rt]) % IO_REGS_COUNT;
			IORegs[addr] = R[rd];
			if (addr == 14 && R[rd] != 0 && IORegs[17] == 0) {
				IORegs[17] = 1;      // Set diskstatus to busy
				disk_timer = 0;      // Reset timer
			}
			fprintf(f_hwtrace, "%d WRITE %s %08X\n", cycles, io_names[addr], R[rd]);
			if (addr == 9) fprintf(f_leds, "%d %08X\n", cycles, R[rd]);
			if (addr == 10) fprintf(f_display, "%d %08X\n", cycles, R[rd]);
			if (addr == 22 && R[rd] == 1)
				Monitor[IORegs[20] & 0xFFFF] = (unsigned char)(IORegs[21] & 0xFF);
			break;
		}
		case 21: halt = 1; break; // halt 
		}

		R[0] = 0; // $zero is constant 0 
		cycles++;
		IORegs[8] = cycles; // clks register 

		// Hardware Updates 
		if (IORegs[11]) { // Timer
			if (IORegs[12] >= IORegs[13]) { IORegs[3] = 1; IORegs[12] = 0; }
			else IORegs[12]++;
		}
		if (IORegs[17]) { // Disk busy
			if (++disk_timer >= 1024) {
				int sector = IORegs[15], m_addr = IORegs[16];
				for (int d = 0; d < SECTOR_SIZE; d++) {
					if (IORegs[14] == 1) MEM[(m_addr + d) & 0xFFF] = Disk[sector][d];
					else if (IORegs[14] == 2) Disk[sector][d] = MEM[(m_addr + d) & 0xFFF];
				}
				IORegs[14] = 0; IORegs[17] = 0; IORegs[4] = 1; disk_timer = 0;
			}
		}
	}

	// Output files
	for (i = 0; i < MEM_SIZE; i++) fprintf(f_memout, "%05X\n", MEM[i] & 0xFFFFF);
	for (i = 2; i < NUM_REGS; i++) fprintf(f_regout, "%08X\n", R[i]);
	for (i = 0; i < DISK_SECTORS * SECTOR_SIZE; i++)
		fprintf(f_diskout, "%05X\n", Disk[i / SECTOR_SIZE][i % SECTOR_SIZE] & 0xFFFFF);
	for (i = 0; i < MONITOR_DIM * MONITOR_DIM; i++) fprintf(f_mon_txt, "%02X\n", Monitor[i]);
	fwrite(Monitor, 1, MONITOR_DIM * MONITOR_DIM, f_mon_yuv);
	fprintf(f_cycles, "%d\n", cycles);

	fclose(f_memout); fclose(f_regout); fclose(f_trace); fclose(f_hwtrace);
	fclose(f_cycles); fclose(f_leds); fclose(f_display); fclose(f_diskout);
	fclose(f_mon_txt); fclose(f_mon_yuv);
	return 0;
}
