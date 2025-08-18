#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

/* Unpacks the 32-bit machine code instruction given into the correct
 * type within the instruction struct */
Instruction parse_instruction(uint32_t instruction_bits) {
  /* YOUR CODE HERE */
  Instruction instruction;

  // add x9, x20, x21   hex: 01 5A 04 B3, binary = 0000 0001 0101 1010 0000 0100 1011 0011
  // Opcode: 0110011 (0x33) Get the Opcode by &ing 0x1111111, bottom 7 bits
  instruction.opcode = instruction_bits & ((1U << 7) - 1);

  // Shift right to move to pointer to interpret next fields in instruction.
  instruction_bits >>= 7;

  switch (instruction.opcode) {
  // R-Type
  case 0x33:
    // instruction: 0000 0001 0101 1010 0000 0100 1, destination : 01001
    instruction.rtype.rd = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    // instruction: 0000 0001 0101 1010 0000, func3 : 000
    instruction.rtype.funct3 = instruction_bits & ((1U << 3) - 1);
    instruction_bits >>= 3;

    // instruction: 0000 0001 0101 1010 0, src1: 10100
    instruction.rtype.rs1 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    // instruction: 0000 0001 0101, src2: 10101
    instruction.rtype.rs2 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    // funct7: 0000 000
    instruction.rtype.funct7 = instruction_bits & ((1U << 7) - 1);
    break;
  // S-type
  case 0x23:
   instruction.stype.imm5 = instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.stype.funct3 = instruction_bits & ((1U<<3) -1);
   instruction_bits>>=3;
   instruction.stype.rs1= instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.stype.rs2 = instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.stype.imm7 = instruction_bits & ((1U<<7)-1);
   break;
   //I-type(1)
   case 0x03:
   instruction.itype.rd = instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.itype.funct3 = instruction_bits & ((1U<<3)-1);
   instruction_bits>>=3;
   instruction.itype.rs1 = instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.itype.imm = instruction_bits & ((1U<<12) -1);
   break;

   //I-type(2)
   case 0x13:
   instruction.itype.rd = instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.itype.funct3 = instruction_bits & ((1U<<3)-1);
   instruction_bits>>=3;
   instruction.itype.rs1 = instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.itype.imm = instruction_bits & ((1U<<12) -1);
   break;

   //I-type(3)
   case 0x73:
   instruction.itype.rd = instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.itype.funct3 = instruction_bits & ((1U<<3)-1);
   instruction_bits>>=3;
   instruction.itype.rs1 = instruction_bits & ((1U<<5)-1);
   instruction_bits>>=5;
   instruction.itype.imm = instruction_bits & ((1U<<12) -1);
   break;



//SB-type:
case 0x63:
instruction.sbtype.imm5 = instruction_bits & ((1U<<5)-1);
instruction_bits>>=5;
instruction.sbtype.funct3 = instruction_bits & ((1U<<3)-1);
instruction_bits>>=3;
instruction.sbtype.rs1 = instruction_bits & ((1U<<5)-1);
instruction_bits>>=5;
instruction.sbtype.rs2 = instruction_bits & ((1U<<5)-1);
instruction_bits>>=5;
instruction.sbtype.imm7 = instruction_bits & ((1U<<7)-1);
break;

//U-type:

case 0x37:
instruction.utype.rd = instruction_bits & ((1U<<5) - 1);
instruction_bits>>=5;
instruction.utype.imm = instruction_bits & ((1U<<20)-1);
break;

//UJ-type:
case 0x6F:
instruction.ujtype.rd = instruction_bits & ((1U<<5) - 1);
instruction_bits>>=5;
instruction.ujtype.imm = instruction_bits & ((1U<<20)-1);
break;


  #ifndef TESTING
  default:
    exit(EXIT_FAILURE);
  #endif
  }
  return instruction;
}

/************************Helper functions************************/
/* Here, you will need to implement a few common helper functions, 
 * which you will call in other functions when parsing, printing, 
 * or executing the instructions. */

/* Sign extends the given field to a 32-bit integer where field is
 * interpreted an n-bit integer. */
int sign_extend_number(unsigned int field, unsigned int n) {
  /* YOUR CODE HERE */
  int msb = (field>>(n-1))&1;
  if(msb == 0){
    return field;
  }else if (msb == 1){
    return field | (~0<<n);// ones appear after the msb
  }
  
}

int get_branch_offset(Instruction instruction) {
  /* YOUR CODE HERE */
  int imm1 = instruction.sbtype.imm5;
  int imm2 = instruction.sbtype.imm7;

  int bit_11 = (imm1 & 1)<<11; // got the last bit in imm1 and shifted into 11th positon
  int bit_12 = ((imm2>>6)&1)<<12;// bit 6 is our bit 12 for 13bit immediate so we shift 6 to the right, mask it and shift back into 12th postion
  int bits_10_to_5 = (imm2&0x3F)<<5 ; // same thing as (imm2 & (1U<<6)-1)<<5), we need to bit shift 5 so that we way we are in the correct postion
  int bits_4_to_1 = ((imm1>>1)&0xF)<<1;// we shift out the last bit because thats bit 11 and then we mask the bits from 4-1 and shift back so bit 0 appears

  return(sign_extend_number((bit_12|bit_11|bits_10_to_5|bits_4_to_1),13));
 
}

/* Returns the number of bytes (from the current PC) to the jump label using the
 * given jump instruction */
int get_jump_offset(Instruction instruction) {
  /* YOUR CODE HERE */
  int imm1 = instruction.ujtype.imm;

  int bit_20 = ((imm1>>19)&1)<<20; //shift the first bit, mask and copy and shift back into 20
  int bits_10_to_1 = ((imm1 & 0x7FE00) >> 9)<<1; // same thing as ((imm1 & (1U<<9)-1))>>9)<<1 mask the bits 10 to 1 and shift into place and shift one to offset
  int bit_11 = ((imm1>>8)&1)<<11; // shift bit 11 to the right mask with and shift back into 11
  int bits_19_to_12 = (imm1&0xFF)<<12; // same thing as (imm1 & (1U<<8)-1)<<12, we need to bitshift so 12 so that way we are in the correct postion
  int full_imm = bit_20 | bits_19_to_12 | bit_11 | bits_10_to_1;

    
  return sign_extend_number(full_imm, 21);

 
}

/* Returns the number of bytes (from the current PC) to the base address using the
 * given store instruction */
int get_store_offset(Instruction instruction) {
  /* YOUR CODE HERE */
  int imm1 = instruction.stype.imm5;
  int imm2 = instruction.stype.imm7;
  int result = (imm2<<5) | imm1; // shifted 5 because imm1 is five bits long
  return (sign_extend_number(result,12));
  
}
/************************Helper functions************************/

void handle_invalid_instruction(Instruction instruction) {
  printf("Invalid Instruction: 0x%08x\n", instruction.bits);
}

void handle_invalid_read(Address address) {
  printf("Bad Read. Address: 0x%08x\n", address);
  exit(-1);
}

void handle_invalid_write(Address address) {
  printf("Bad Write. Address: 0x%08x\n", address);
  exit(-1);
}