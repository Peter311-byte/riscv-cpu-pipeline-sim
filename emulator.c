#include <stdio.h> // for stderr
#include <stdlib.h> // for exit()
#include "types.h"
#include "utils.h"
#include "riscv.h"

void execute_rtype(Instruction, Processor *);
void execute_itype_except_load(Instruction, Processor *);
void execute_branch(Instruction, Processor *);
void execute_jal(Instruction, Processor *);
void execute_load(Instruction, Processor *, Byte *);
void execute_store(Instruction, Processor *, Byte *);
void execute_ecall(Processor *, Byte *);
void execute_lui(Instruction, Processor *);

void execute_instruction(uint32_t instruction_bits, Processor *processor,Byte *memory) {    
    Instruction instruction = parse_instruction(instruction_bits);
    switch(instruction.opcode) {
        case 0x33:
            execute_rtype(instruction, processor);
            break;
        case 0x13:
            execute_itype_except_load(instruction, processor);
            break;
        case 0x73:
            execute_ecall(processor, memory);
            break;
        case 0x63:
            execute_branch(instruction, processor);
            break;
        case 0x6F:
            execute_jal(instruction, processor);
            break;
        case 0x23:
            execute_store(instruction, processor, memory);
            break;
        case 0x03:
            execute_load(instruction, processor, memory);
            break;
        case 0x37:
            execute_lui(instruction, processor);
            break;
        default: // undefined opcode
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }
}

void execute_rtype(Instruction instruction, Processor *processor) {
    switch (instruction.rtype.funct3) {

        case 0x0:  // add, mul, sub
            switch (instruction.rtype.funct7) {
                case 0x0:
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) +
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                case 0x1:
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) *
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                case 0x20:
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) -
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;

        case 0x4:  // xor, div
            switch (instruction.rtype.funct7) {
                case 0x0:
                    processor->R[instruction.rtype.rd] =
                        processor->R[instruction.rtype.rs1] ^
                        processor->R[instruction.rtype.rs2];
                    break;
                case 0x01:
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) /
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;

        case 0x6:  // or, rem
            switch (instruction.rtype.funct7) {
                case 0x0:
                    processor->R[instruction.rtype.rd] =
                        processor->R[instruction.rtype.rs1] |
                        processor->R[instruction.rtype.rs2];
                    break;
                case 0x01:
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) %
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;

        case 0x7:  // and, remu
            switch (instruction.rtype.funct7) {
                case 0x0:
                    processor->R[instruction.rtype.rd] =
                        processor->R[instruction.rtype.rs1] &
                        processor->R[instruction.rtype.rs2];
                    break;
                case 0x01:
                    processor->R[instruction.rtype.rd] =
                        processor->R[instruction.rtype.rs1] %
                        processor->R[instruction.rtype.rs2];
                    break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;

        case 0x1:  // sll, mulh
            switch (instruction.rtype.funct7) {
                case 0x00:
                    processor->R[instruction.rtype.rd] =
                        processor->R[instruction.rtype.rs1] <<
                        (processor->R[instruction.rtype.rs2] & 0x1F);
                    break;
                case 0x01: {
                    sWord rs1_val = (sWord)processor->R[instruction.rtype.rs1];
                    sWord rs2_val = (sWord)processor->R[instruction.rtype.rs2];
                    sDouble full_product = (sDouble)rs1_val * (sDouble)rs2_val;
                    processor->R[instruction.rtype.rd] = (sWord)(full_product >> 32);
                    break;
                }
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;

        case 0x5:  // srl, sra, divu
            switch (instruction.rtype.funct7) {
                case 0x0:
                    processor->R[instruction.rtype.rd] =
                        processor->R[instruction.rtype.rs1] >>
                        (processor->R[instruction.rtype.rs2] & 0x1F);
                    break;
                case 0x20:
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) >>
                        (processor->R[instruction.rtype.rs2] & 0x1F);
                    break;
                case 0x01:
                    processor->R[instruction.rtype.rd] =
                        processor->R[instruction.rtype.rs1] /
                        processor->R[instruction.rtype.rs2];
                    break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;

        case 0x2:  // slt, mulhsu
            switch (instruction.rtype.funct7) {
                case 0x00:
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1] <
                         (sWord)processor->R[instruction.rtype.rs2]) ? 1 : 0;
                    break;
                case 0x01: {
                    sWord rs1_val = (sWord)processor->R[instruction.rtype.rs1];
                    Word rs2_val = (Word)processor->R[instruction.rtype.rs2];
                    sDouble product = (sDouble)rs1_val * (sDouble)rs2_val;
                    processor->R[instruction.rtype.rd] = (sWord)(product >> 32);
                    break;
                }
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;

        case 0x3:  // sltu, mulhu
            switch (instruction.rtype.funct7) {
                case 0x00:
                    processor->R[instruction.rtype.rd] =
                        (processor->R[instruction.rtype.rs1] <
                         processor->R[instruction.rtype.rs2]) ? 1 : 0;
                    break;
                case 0x01: {
                    Word rs1_val = (Word) processor->R[instruction.rtype.rs1];
                    Word rs2_val = (Word)processor->R[instruction.rtype.rs2];
                    Double product = (Double)rs1_val * (Double)rs2_val;
                    processor->R[instruction.rtype.rd] = (Word)(product >> 32);
                    break;
                }
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;

        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }

    processor->PC += 4;
}
void execute_itype_except_load(Instruction instruction, Processor *processor) {
    switch (instruction.itype.funct3) {
        /* YOUR CODE HERE */
        case 0x0:{
            sWord imm = sign_extend_number(instruction.itype.imm, 12);
            processor->R[instruction.itype.rd] = 
            (sWord) processor->R[instruction.itype.rs1] + imm;
            break;

        }
              
        case 0x4:{
            sWord imm = sign_extend_number(instruction.itype.imm,12);
            processor->R[instruction.itype.rd] = 
            (sWord) processor->R[instruction.itype.rs1] ^ imm;
            break;
        }
            
        case 0x6:{
            sWord imm = sign_extend_number(instruction.itype.imm,12);
            processor->R[instruction.itype.rd] = 
            (sWord) processor->R[instruction.itype.rs1] | imm;
            break;

        }
            
        case 0x7:{
            sWord imm = sign_extend_number(instruction.itype.imm,12);
            processor->R[instruction.itype.rd] = 
            (sWord) processor->R[instruction.itype.rs1] & imm;
            break;

        }
            
        case 0x1:
            if((instruction.itype.imm >> 5) == 0x00){
                processor->R[instruction.itype.rd] = 
                processor->R[instruction.itype.rs1]<<(instruction.itype.imm & 0x1F);
                break;
            }else{
                handle_invalid_instruction(instruction);
                exit(-1);
                break;
            }
        case 0x5:
            if((instruction.itype.imm >> 5) == 0x00){
                processor->R[instruction.itype.rd] = 
                processor->R[instruction.itype.rs1]>>(instruction.itype.imm & 0x1F);
                break;
            }else if ((instruction.itype.imm >> 5) == 0x20){
                 processor->R[instruction.itype.rd] = 
                (sWord)processor->R[instruction.itype.rs1]>>(instruction.itype.imm & 0x1F);
                break;

            }else {
                handle_invalid_instruction(instruction);
                exit(-1);
                break;
            }
        case 0x2:{
            sWord imm = sign_extend_number(instruction.itype.imm,12);
            processor->R[instruction.itype.rd] =
            (((sWord)processor->R[instruction.itype.rs1])<(imm))?1:0;
            break;

        }
            
        case 0x3:{
            uint32_t imm = sign_extend_number(instruction.itype.imm,12);
            processor->R[instruction.itype.rd] =
            ((processor->R[instruction.itype.rs1])<(imm))?1:0;
            break;

        }
            

        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }
    processor->PC+=4;
}

void execute_ecall(Processor *p, Byte *memory) {
    Register i;
    
    // syscall number is given by a0 (x10)
    // argument is given by a1
    switch(p->R[10]) {
        case 1: // print an integer
            printf("%d",p->R[11]);
            p->PC += 4;
            break;
        case 4: // print a string
            for(i=p->R[11];i<MEMORY_SPACE && load(memory,i,LENGTH_BYTE);i++) {
                printf("%c",load(memory,i,LENGTH_BYTE));
            }
            p->PC += 4;
            break;
        case 10: // exit
            printf("exiting the simulator\n");
            exit(0);
            break;
        case 11: // print a character
            printf("%c",p->R[11]);
            p->PC += 4;
            break;
        default: // undefined ecall
            printf("Illegal ecall number %d\n", p->R[10]);
            exit(-1);
            break;
    }
}

void execute_branch(Instruction instruction, Processor *processor) {
    sWord imm = get_branch_offset(instruction);
    switch (instruction.sbtype.funct3) {
        /* YOUR CODE HERE */
        case 0x0:
            if((sWord)processor->R[instruction.sbtype.rs1] == (sWord)processor->R[instruction.sbtype.rs2]){
                processor->PC +=imm;
                return;
            }
            break;
        case 0x1:
            if((sWord)processor->R[instruction.sbtype.rs1] != (sWord)processor->R[instruction.sbtype.rs2]){
                processor->PC +=imm;
                return;
            }
            break;
        case 0x4:
            if((sWord)processor->R[instruction.sbtype.rs1] < (sWord)processor->R[instruction.sbtype.rs2]){
                processor->PC +=imm;
                return;
            }
            break;
        case 0x5:
             if((sWord)processor->R[instruction.sbtype.rs1] >= (sWord)processor->R[instruction.sbtype.rs2]){
                processor->PC +=imm;
                return;
            }
            break;
        case 0x6:
             if(processor->R[instruction.sbtype.rs1] < processor->R[instruction.sbtype.rs2]){
                processor->PC +=imm;
                return;
            }
            break;
        case 0x7:
             if(processor->R[instruction.sbtype.rs1] >= processor->R[instruction.sbtype.rs2]){
                processor->PC +=imm;
                return;
            }

            break; 
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }
    processor->PC += 4;
}

void execute_load(Instruction instruction, Processor *processor, Byte *memory) {
    sWord imm = sign_extend_number(instruction.itype.imm, 12);
    Address addr = processor->R[instruction.itype.rs1] + imm;

    switch (instruction.itype.funct3) {
        case 0x0: { // LB
            sByte val = (sByte) load(memory, addr, LENGTH_BYTE);
            processor->R[instruction.itype.rd] = (sWord) val;
            break;
        }
        case 0x1: { // LH
            sHalf val = (sHalf) load(memory, addr, LENGTH_HALF_WORD);
            processor->R[instruction.itype.rd] = (sWord) val;
            break;
        }
        case 0x2: { // LW
            processor->R[instruction.itype.rd] = load(memory, addr, LENGTH_WORD);
            break;
        }
        case 0x4: { // LBU
            Byte val = load(memory, addr, LENGTH_BYTE);
            processor->R[instruction.itype.rd] = val;
            break;
        }
        case 0x5: { // LHU
            Half val = load(memory, addr, LENGTH_HALF_WORD);
            processor->R[instruction.itype.rd] = val;
            break;
        }
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }
     processor->PC +=4;
}

void execute_store(Instruction instruction, Processor *processor, Byte *memory) {
    // Build 12-bit signed immediate from imm7 and imm5 fields of S-type instruction
    sWord imm = get_store_offset(instruction);
    Address address = processor->R[instruction.stype.rs1] + imm;
    Word value = processor->R[instruction.stype.rs2];

    switch (instruction.stype.funct3) {
        case 0x0: // SB (store byte)
            store(memory, address, LENGTH_BYTE, value);
            break;
        case 0x1: // SH (store half-word)
            store(memory, address, LENGTH_HALF_WORD, value);
            break;
        case 0x2: // SW (store word)
            store(memory, address, LENGTH_WORD, value);
            break;
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }

    processor->PC += 4;
}

void execute_jal(Instruction instruction, Processor *processor) {
    sWord imm = get_jump_offset(instruction);  // Use helper function
    processor->R[instruction.ujtype.rd] = processor->PC + 4;
    processor->PC += imm;
}

void execute_lui(Instruction instruction, Processor *processor) {
    processor->R[instruction.utype.rd] = instruction.utype.imm << 12;// Load upper immediate: place imm[31:12] in upper 20 bits, fill lower bits with zeros
    processor->PC +=4;
}

void store(Byte *memory, Address address, Alignment alignment, Word value) {
    /* YOUR CODE HERE */
    if(alignment == LENGTH_WORD){
        Word temp = value;
        Byte Byte0 = temp & 0xFF;
        temp = temp>>8;
        Byte Byte1 = (temp) & 0xFF;
        temp = temp>>8;
        Byte Byte2 = (temp)& 0xFF;
        temp = temp>>8;
        Byte Byte3 = (temp)& 0xFF;

        memory[address] = Byte0;
        memory[address+1] = Byte1;
        memory[address+2] = Byte2;
        memory[address+3] = Byte3;
    }else if (alignment == LENGTH_BYTE){
        memory[address] = (Byte)(value&0xFF);
    } else if (alignment == LENGTH_HALF_WORD){
        Byte Byte0 = value & 0xFF;
        Byte Byte1 = (value>>8) & 0xFF;
        memory[address] = Byte0;
        memory[address+1] = Byte1;
    }else {
        printf("Error: Unrecognized alignment %d\n", alignment);
        exit(-1);
    }

}

Word load(Byte *memory, Address address, Alignment alignment) {
    if(alignment == LENGTH_BYTE) {
        return memory[address];
    } else if(alignment == LENGTH_HALF_WORD) {
        return (memory[address+1] << 8) + memory[address];
    } else if(alignment == LENGTH_WORD) {
        return (memory[address+3] << 24) + (memory[address+2] << 16)
               + (memory[address+1] << 8) + memory[address];
    } else {
        printf("Error: Unrecognized alignment %d\n", alignment);
        exit(-1);
    }
}