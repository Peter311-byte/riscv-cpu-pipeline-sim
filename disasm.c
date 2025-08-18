#include <stdio.h> // for stderr
#include <stdlib.h> // for exit()
#include "types.h"
#include "utils.h"

void print_rtype(char *, Instruction);
void print_itype_except_load(char *, Instruction, int);
void print_load(char *, Instruction);
void print_store(char *, Instruction);
void print_branch(char *, Instruction);
void print_lui(Instruction);
void print_jal(Instruction);
void print_ecall(Instruction);
void write_rtype(Instruction);
void write_itype_except_load(Instruction); 
void write_load(Instruction);
void write_store(Instruction);
void write_branch(Instruction);


void decode_instruction(uint32_t instruction_bits) {
    if(instruction_bits == 0){
        printf("\n");
        return;
    }
    Instruction instruction = parse_instruction(instruction_bits);
    switch(instruction.opcode) {
    
        case 0x33: //case r type
            write_rtype(instruction); 
            break;
        case 0x13:
            write_itype_except_load(instruction); // no load instructions for this itype op code
            break;
        case 0x3:
            write_load(instruction); // there are load instructions for this one
            break;
        case 0x23:
            write_store(instruction);
            break;
        case 0x63:
            write_branch(instruction);
            break;
        case 0x37:
            print_lui(instruction);
            break;
        case 0x6F:
            print_jal(instruction);
            break;
        case 0x73:
            print_ecall(instruction);
            break;
        default: // undefined opcode
            handle_invalid_instruction(instruction);
            break;
    }
}

void write_rtype(Instruction instruction) {

    switch (instruction.rtype.funct3) {
        case 0x0: // we look at funct3 and funct 3 it self has 3 different possiblties 0x00,0x01,0x20
            switch (instruction.rtype.funct7) {
                case 0x0:
		  print_rtype("add", instruction);
                    break;
		        case 0x1:
                    print_rtype("mul", instruction);
                    break;
                case 0x20:
                    print_rtype("sub", instruction);
                    break;
                default:
                    handle_invalid_instruction(instruction);
                break;      
            }
            break;
        case 0x1:
            switch (instruction.rtype.funct7) {
                case 0x0:
		  print_rtype("sll", instruction);
                    break;
		    case 0x1:
                    print_rtype("mulh", instruction);
                    break;
                    default:
                    handle_invalid_instruction(instruction);
                break;      
            }
            break;
        case 0x2:
            switch (instruction.rtype.funct7) {
                case 0x0:
		            print_rtype("slt", instruction);
                    break;
                    default:
                    handle_invalid_instruction(instruction);
                break;      
            }
            break;
        case 0x4:
            switch (instruction.rtype.funct7) {
                case 0x0:
		        print_rtype("xor", instruction);
                    break;
                case 0x1:
		        print_rtype("div", instruction);
                    break;
                    default:
                    handle_invalid_instruction(instruction);
                break;      
            }
            break;
            case 0x5:
            switch (instruction.rtype.funct7) {
                case 0x0:
		        print_rtype("srl", instruction);
                    break;
                case 0x20:
		        print_rtype("sra", instruction);
                    break;
                    default:
                    handle_invalid_instruction(instruction);
                break;      
            }
            break;
            case 0x6:
            switch (instruction.rtype.funct7) {
                case 0x0:
		        print_rtype("or", instruction);
                    break;
                case 0x1:
		        print_rtype("rem", instruction);
                    break;
                    default:
                    handle_invalid_instruction(instruction);
                break;      
            }
            break;
            case 0x7:
            switch (instruction.rtype.funct7) {
                case 0x0:
		        print_rtype("and", instruction);
                    break;
                    default:
                    handle_invalid_instruction(instruction);
                break;      
            }
            break;
        default:
            handle_invalid_instruction(instruction);
        break;
    }
}

void write_itype_except_load(Instruction instruction) {
    switch (instruction.itype.funct3) {
        case 0x0:  // addi doesn't have immediate
            print_itype_except_load("addi", instruction, instruction.itype.imm);
            break;
        case 0x1:  // slli (check funct7 bits from imm[11:5])
            if ((instruction.itype.imm >> 5) == 0x00) { // bits 5:11 must be zero, check green card
                print_itype_except_load("slli", instruction, instruction.itype.imm & 0x1F);
            } else {
                handle_invalid_instruction(instruction);
            }
            break;
        case 0x2:  // slti
            print_itype_except_load("slti", instruction, instruction.itype.imm);
            break;
        case 0x4:  // xori
            print_itype_except_load("xori", instruction, instruction.itype.imm);
            break;
        case 0x5:  // srli or srai
            switch ((instruction.itype.imm >> 5) & 0x7F) { // masking 5:11 bits
                case 0x00:
                    print_itype_except_load("srli", instruction, instruction.itype.imm & 0x1F);
                    break;
                case 0x20:
                    print_itype_except_load("srai", instruction, instruction.itype.imm & 0x1F);
                    break;
                default:	
                    handle_invalid_instruction(instruction);
                    break;
            }
            break;
        case 0x6:  // ori
            print_itype_except_load("ori", instruction, instruction.itype.imm);
            break;
        case 0x7:  // andi
            print_itype_except_load("andi", instruction, instruction.itype.imm);
            break;
        default:
            handle_invalid_instruction(instruction);
            break;
    }
}

void write_load(Instruction instruction) {
    switch (instruction.itype.funct3) {
        case 0x0:  // lb
            print_load("lb", instruction);
            break;
        case 0x1:  // lh
            print_load("lh", instruction);
            break;
        case 0x2:  // lw
            print_load("lw", instruction);
            break;
        case 0x4:  // lbu
            print_load("lbu", instruction);
            break;
        case 0x5:  // lhu
            print_load("lhu", instruction);
            break;
        default:
            handle_invalid_instruction(instruction);
            break;
    }
}

  
void write_store(Instruction instruction) {
    switch (instruction.stype.funct3) {
      case 0x0:
            print_store("sb",instruction);
            break;
        case 0x1:
            print_store("sh",instruction);
            break;
        case 0x2:
            print_store("sw",instruction);
            break;
         /*
        Not aloud since we are using 32bits not 64 bits RISC-V
        case 0x3:
            print_store("sd",instruction);
            break;
         */ 
        default:
            handle_invalid_instruction(instruction);
            break;
    }
}

void write_branch(Instruction instruction) {
    switch (instruction.sbtype.funct3) {
        case 0x0:  // beq
            print_branch("beq", instruction);
            break;
        case 0x1:  // bne
            print_branch("bne", instruction);
            break;
        case 0x4:  // blt
            print_branch("blt", instruction);
            break;
        case 0x5:  // bge
            print_branch("bge", instruction);
            break;
        case 0x6:  // bltu
            print_branch("bltu", instruction);
            break;
        case 0x7:  // bgeu
            print_branch("bgeu", instruction);
            break;
        default:
            handle_invalid_instruction(instruction);
            break;
    }
}


void print_rtype(char *name, Instruction instruction) {
  printf(RTYPE_FORMAT, name, instruction.rtype.rd, instruction.rtype.rs1,instruction.rtype.rs2); //RTYPE_FORMAT is a macro that defines how the instruction output is supposed to like
}

void print_itype_except_load(char *name, Instruction instruction, int imm) {
    // Sign-extend the 12-bit immediate to 32 bits
    if (imm & 0x800) {  // Check if sign bit is set (bit 11) // check if the msb is one to sign extend
        imm |= 0xFFFFF000;  // Sign extend
    }
    printf(ITYPE_FORMAT, name, instruction.itype.rd, instruction.itype.rs1, imm);
}


void print_load(char *name, Instruction instruction) {
    int imm = instruction.itype.imm;
    // Sign-extend the 12-bit immediate
    if (imm & 0x800) {
        imm |= 0xFFFFF000;
    }
    printf(MEM_FORMAT, name, instruction.itype.rd, imm, instruction.itype.rs1);
}
void print_store(char *name, Instruction instruction) {
    int imm = get_store_offset(instruction);
    printf(MEM_FORMAT, name, instruction.stype.rs2, imm, instruction.stype.rs1);
}


void print_branch(char *name, Instruction instruction) {
    int offset = get_branch_offset(instruction);
    printf(BRANCH_FORMAT, name, instruction.sbtype.rs1, instruction.sbtype.rs2, offset);
}



void print_lui(Instruction instruction) {
    printf(LUI_FORMAT, instruction.utype.rd, instruction.utype.imm); // only wants the upper bits, so we don't need to sign extend
}


void print_jal(Instruction instruction) {
    int offset = get_jump_offset(instruction);
    printf(JAL_FORMAT, instruction.ujtype.rd, offset);
}


void print_ecall(Instruction instruction) {
    printf(ECALL_FORMAT);
}