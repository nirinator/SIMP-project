// Libraries used in the code, plus _CRT_SECURE_NO_WARNINGS used to ignore warnings
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Constants used in the code
#define MAX_LINE_LEN 500
#define MAX_LABEL_LEN 50
#define MAX_LABELS 500
#define MEM_SIZE 4096

// Definig a label struct, having a name and an adress it points to
typedef struct {
    char name[MAX_LABEL_LEN];
    int address;
} Label;

// Setting an array of labels, and a counter to the number of labels
Label labels[MAX_LABELS];
int label_count = 0;

// This is the main memory and it would be later copied to the output. since for each line we need to represent a five digit number (in hexadecimal)
// plus \0, we need 6
char memory[MEM_SIZE][6];
int max_mem_idx = 0;

// Registers list
const char* reg_names[] = {
    "$zero", "$imm", "$v0", "$a0", "$a1", "$a2", "$a3", "$t0",
    "$t1", "$t2", "$s0", "$s1", "$s2", "$gp", "$sp", "$ra"
};

// Opcodes list
const char* op_names[] = {
    "add", "sub", "mul", "and", "or", "xor", "sll", "sra", "srl",
    "beq", "bne", "blt", "bgt", "ble", "bge", "jal", "lw", "sw",
    "reti", "in", "out", "halt"
};

// Utilized Functions

// A function given a reg name in assembly code, iterates through the list of regs and if finds it, returns its id in the reg list.
// If doesn't find returns 0, if no name is given returns 0
int get_reg_id(char* str) {
    if (!str) return 0;
    for (int i = 0; i < 16; i++) {
        if (strcmp(str, reg_names[i]) == 0) return i;
    }
    return 0; // Default or Error
}


// A function given a operation name in assembly code, iterates through the list of ops and if finds it, returns its id in the op list.
// If doesn't find returns 0, if no name is given returns 0
int get_opcode_id(char* str) {
    if (!str) return -1;
    for (int i = 0; i < 22; i++) {
        if (strcmp(str, op_names[i]) == 0) return i;
    }
    return -1;
}


// A function receiving a label and its address, and if there is enought free spapce in the labels' array, it stores it in it.
// The function is used for pass 1, when we want to exctract all the useful data into variables, so that in pass 2 it would be used
void add_label(char* name, int address) {
    if (label_count >= MAX_LABELS) return;
    strcpy(labels[label_count].name, name);
    labels[label_count].address = address;
    label_count++;
}


// A function dealing with finding the adress of a given label in the code. If the label name given is stored in the labels array (found by iteration on it)
// the function returns the adress to which this label leads. If the label isn't stored in the array returns -1
// The function is used in pass 2
int get_label_address(char* name) {
    for (int i = 0; i < label_count; i++) {
        if (strcmp(labels[i].name, name) == 0) return labels[i].address;
    }
    return -1; // Not found
}


// This function checks whether on of the inputs is an integer (which means register $imm is being used)
// This function lets us know whether we are dealing with an I-type command
int uses_immediate(int rd, int rs, int rt) {
    return (rd == 1 || rs == 1 || rt == 1);
}


// After all the needed calculations for this program are made, this function is used to print all the converted code (from assembly to machine code)
// into the output file that would be fed into the simulator.
// notice that max_mem_idx is a global variable that counts the maximal number of lines that need to me printed, so that we wont print just many
// rows of zeros until the end of the file (it is assumed by the simulator that if the memin.txt file isnt filled completely it means the
// rest up until the end is just zeros so no need to write it all)
void write_mem(int addr, int val) {
    if (addr < MEM_SIZE) {
        sprintf(memory[addr], "%05X", val & 0xFFFFF);
        if (addr > max_mem_idx) max_mem_idx = addr;
    }
}

// The main function


int main(int argc, char* argv[]) {
    // This line initiates a variable line that would be used to take care of ech input line, and another usedful temp_line for the same purpose.
    char line[MAX_LINE_LEN], temp_line[MAX_LINE_LEN];
    // This line initiates the pc counter that would count the number of the line we are at.
    int pc = 0;
    // Initiates the main memory to 00000
    for (int i = 0; i < MEM_SIZE; i++) strcpy(memory[i], "00000");


    // These lines make sure that we receive 3 input arguments
    if (argc != 3) {
        printf("Usage: asm.exe program.asm memin.txt\n");
        return 1;
    }

    // This stack of code is used to open the second argument that is the assembly code using the FILE pointer in order to be used as the input file
    // and opens the third argument that is the memin.txt file using the FILE pointer in order to be used as the input file
    // if either of the files fails to open it returns 1
    FILE* fin = fopen(argv[1], "r");
    FILE* fout = fopen(argv[2], "w");
    if (!fin || !fout) {
        printf("Error opening files.\n");
        return 1;
    }


    // This stack of code runs pass 1, the part of the code that receives the crude assembly lines, and stores the needed data in the variables 
    // initialized above. It goes in a loop on each input line the furthur described code.
    while (fgets(line, MAX_LINE_LEN, fin)) {

        // These lines identify the comments and remove them (by puting \0, which would stop the program in pass 2 to read it effectivly removing it)
        char* comment = strchr(line, '#');
        if (comment) *comment = '\0';

        // These lines' purpose is to identify an empty line. strtok here finds the first instance of space/tab/ / /or \n (jump line) and cuts
        // the lines to all its components.
        // If nothing is left it means the line had no commands and so the code sgould move to the next iteration.
        // temp_line ws needed here since strtok destroyed the data it received so a copy had to be made to work on.
        strcpy(temp_line, line);
        char* token = strtok(temp_line, " \t\n,");
        if (!token) continue; // Empty line

        // These lines check whether the token (the first segment of the line found in the code above) contains : thus meaning it is a label
        // If it does, i strips the : and saves it to the labels array (together with the pc, to mark where it was found)
        // Then it moves to the next component of the line
        // If the first component wasn't a label, the code jumps to the rest of the code, unless there is nothing bus a label, in this case
        // The loop is sent to the next iteration.
        if (strchr(token, ':')) {
            token[strlen(token) - 1] = '\0';
            add_label(token, pc);
            token = strtok(NULL, " \t\n,");
        }
        if (!token) continue;


        // The code has to support also an input of the type word, which is a command that tells the program to insert a value in a specific place.
        // In pass 1 we just increment pc by 1 to save space for this command and jump to the next iteration.
        if (strcmp(token, ".word") == 0) {
            pc++;
            continue;
        }

        // These lines store all the components of the assembly line that are part of the I-type or R-type command.
        // args would hold all these components. the token found earlier is the first component, and using the strtok in a loop we put all the
        // rest of the components one by one in the args by the order they appear.
        char* args[5];
        int arg_count = 0;
        args[0] = token; // Opcode
        while (arg_count < 4) {
            token = strtok(NULL, " \t\n,");
            if (!token) break;
            args[++arg_count] = token;
        }

        // After inserting the components to args, the first component is a command (like add, sub, etc), but the next 3 are names of registers
        // So the next lines check whether there are enough arguments (the input assembly line might be defected, for example add command that indicates 
        // only two or one register), and if there are, it retrieves the index of the relevant reg and puts it in rd/rs/rt
        int rd = (arg_count >= 1) ? get_reg_id(args[1]) : 0;
        int rs = (arg_count >= 2) ? get_reg_id(args[2]) : 0;
        int rt = (arg_count >= 3) ? get_reg_id(args[3]) : 0;

        // This line that comes at the end of the code increases the pc by one, since for every command line we store one line space
        pc++;

        // If any of the regs if 1, it means we use the $imm reg, so on top of the stored data, a number exists in the end of the command (an I-type command)
        // And since there isnt enought space in one line (20 bits), and so we need to save space for an additional line, by increasing pc by an additional 1.
        if (uses_immediate(rd, rs, rt)) {
            pc++;
        }
    }

    // --- PASS 2: Translation ---

    // In pass 2 we go through the code again so we need to rewind and set the pc back to 0
    rewind(fin);
    pc = 0;


    // קטע קוד דומה היה במעבר 1 עם ההבדל ששם גם שמרנו את הלייבל, אני רוצה לשים אותו בפונקציה נפרדת, ששם כשנרצה להוסיף לייבל למחסנית נבדוק האם כבר יש
    // מחסנית ב-פיסי הזה, וכך נבדיל בין מעבר 1 ו-2, הקוד עובד גם ככה, זה פשוט יהיה בפונקציה נפרדת, יותר מסודר
    while (fgets(line, MAX_LINE_LEN, fin)) {
        char* comment = strchr(line, '#');
        if (comment) *comment = '\0';

        char* token = strtok(line, " \t\n,");
        if (!token) continue;

        if (strchr(token, ':')) {
            token = strtok(NULL, " \t\n,");
        }
        if (!token) continue;

        // These lines handle the case of a word command. The second component is the address to which we need to insert the number that is given
        // in the third component
        if (strcmp(token, ".word") == 0) {
            char* s_addr = strtok(NULL, " \t\n,");
            char* s_data = strtok(NULL, " \t\n,");
            // In case the adress and the number exist, we use write_mem to write the number in the right address. the atoi is used to convert the 
            // adress and numer given as a string to an integer.
            if (s_addr && s_data) {
                // int addr = atoi(s_addr);
                // int data = atoi(s_data);
                int addr = (int)strtol(s_addr, NULL, 0);
                int data = (int)strtol(s_data, NULL, 0);
                write_mem(addr, data);
            }
            continue;
        }

        // In these lines all the assembly line components are saved in a variable.
        int opcode = get_opcode_id(token);
        char* s_rd = strtok(NULL, " \t\n,");
        char* s_rs = strtok(NULL, " \t\n,");
        char* s_rt = strtok(NULL, " \t\n,");
        char* s_imm = strtok(NULL, " \t\n,");

        // In these lines, rd,rs,rt receive the id of their reg according to the assembly line. if that is an I-type command, we set the last variable
        // to 1, otherwise to 0
        int rd = get_reg_id(s_rd);
        int rs = get_reg_id(s_rs);
        int rt = get_reg_id(s_rt);
        int imm_val = 0;

        // checks whether the assembly line calls the &imm reg
        int is_imm = uses_immediate(rd, rs, rt);

        // If the assembly line calls an &imm reg and it indeed contains a number as the last argument
        if (is_imm && s_imm) {
            // Check if label or number, if it is a label it retrieves its adress, if it is a number it saves it as an integer
            if (isalpha(s_imm[0])) {
                imm_val = get_label_address(s_imm);
            }
            else {
                //imm_val = atoi(s_imm);
                imm_val = (int)strtol(s_imm, NULL, 0);
            }
        }

        // These lines stack all the numbers that represent the assembly line data according to the op and reg arrays. This is then sent to the write_mem
        // to insert it to the output file in the right format.
        int inst = 0;
        inst |= (opcode & 0xFF) << 12;
        inst |= (rd & 0xF) << 8;
        inst |= (rs & 0xF) << 4;
        inst |= (rt & 0xF);

        write_mem(pc, inst);
        pc++;

        // is_imm == 1 means we used the $imm reg and so this is an I-type command, it is either a label adress or a number used in calculation
        // In any case, this is a number, too big to be stored in a single line with the rest of the command and so it is stored in a separate line
        if (is_imm) {
            write_mem(pc, imm_val);
            pc++;
        }
    }

    // These lines go through the main memory line by line and print it to the memin.txt output file
    for (int i = 0; i <= max_mem_idx; i++) {
        fprintf(fout, "%s\n", memory[i]);
    }

    // Closes the used files.
    fclose(fin);
    fclose(fout);
    return 0;
}