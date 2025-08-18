#include <stdbool.h>
#include "cache.h"
#include "riscv.h"
#include "types.h"
#include "utils.h"
#include "pipeline.h"
#include "stage_helpers.h"

uint64_t mem_access_counter = 0;
uint64_t total_cycle_counter = 0;
uint64_t miss_count = 0;
uint64_t hit_count = 0;
uint64_t stall_counter = 0;
uint64_t branch_counter = 0;
uint64_t fwd_exex_counter = 0;
uint64_t fwd_exmem_counter = 0;

simulator_config_t sim_config = {0};

///////////////////////////////////////////////////////////////////////////////

void bootstrap(pipeline_wires_t* pwires_p, pipeline_regs_t* pregs_p, regfile_t* regfile_p)
{
  // PC src must get the same value as the default PC value
  pwires_p->pc_src0 = regfile_p->PC;

  pwires_p -> forwardA = 0;
  pwires_p -> forwardB = 0;

  pwires_p ->stall = false;
  // pwires_p -> flush = false;
}

///////////////////////////
/// STAGE FUNCTIONALITY ///
///////////////////////////

/**
 * STAGE  : stage_fetch
 * output : ifid_reg_t
 **/ 
ifid_reg_t stage_fetch(pipeline_wires_t* pwires_p, regfile_t* regfile_p, Byte* memory_p)
{
    ifid_reg_t ifid_reg = {0};
    Word pc = regfile_p->PC;
    Word instruction_bits = 0;
    for(int i = 0; i<4; ++i){
      Byte b = *(memory_p + pc + i);
      instruction_bits |= (b<<8*i);
    }
    ifid_reg.instr = parse_instruction(instruction_bits);
    ifid_reg.instr_addr = pc;
    ifid_reg.instr_bits = instruction_bits;
    #ifdef DEBUG_CYCLE
    printf("[IF ]: Instruction [%08x]@[%08x]: ", instruction_bits, pc);
    decode_instruction(instruction_bits);
    #endif

   
  return ifid_reg;
}

/**
 * STAGE  : stage_decode
 * output : idex_reg_t
 **/ 
idex_reg_t stage_decode(ifid_reg_t ifid_reg, pipeline_wires_t* pwires_p, regfile_t* regfile_p)
{
  idex_reg_t idex_reg = {0};
  Instruction instr = ifid_reg.instr;
  idex_reg.instr = instr;
  idex_reg.instr_addr = ifid_reg.instr_addr;
  idex_reg.imm = gen_imm(instr);
  idex_reg_t controlsignals = gen_control(instr);

  idex_reg.alu_src     = controlsignals.alu_src;
  idex_reg.mem_to_reg  = controlsignals.mem_to_reg;
  idex_reg.reg_write   = controlsignals.reg_write;
  idex_reg.mem_read    = controlsignals.mem_read;
  idex_reg.mem_write   = controlsignals.mem_write;
  idex_reg.branch      = controlsignals.branch;
  idex_reg.alu_op      = controlsignals.alu_op;

  switch(instr.opcode){
    case 0x33: // R-type
      idex_reg.data1 = regfile_p->R[instr.rtype.rs1];
      idex_reg.data2 = regfile_p->R[instr.rtype.rs2];
      idex_reg.rd    = instr.rtype.rd;
      idex_reg.rs1 = instr.rtype.rs1;
      idex_reg.rs2 = instr.rtype.rs2;
      break;

    case 0x03: // I-type Load
    case 0x13: // I-type ALU
    case 0x67: // JALR
    case 0x73: // ECALL
      idex_reg.data1 = regfile_p->R[instr.itype.rs1];
      idex_reg.rd    = instr.itype.rd;
      idex_reg.rs1 = instr.itype.rs1;
      idex_reg.rs2 = 0;
      break;

    case 0x23: // S-type (Store)
      idex_reg.data1 = regfile_p->R[instr.stype.rs1];  // base address
      idex_reg.data2 = regfile_p->R[instr.stype.rs2];  // value to store
      idex_reg.rs1 = instr.stype.rs1;
      idex_reg.rs2 = instr.stype.rs2;
      break;

    case 0x63: // SB-type (Branch)
      idex_reg.data1 = regfile_p->R[instr.sbtype.rs1];
      idex_reg.data2 = regfile_p->R[instr.sbtype.rs2];
      idex_reg.rs1 = instr.sbtype.rs1;
      idex_reg.rs2 = instr.sbtype.rs2;
      break;

    case 0x6F: // UJ-type (JAL)
      idex_reg.rd = instr.ujtype.rd;
      idex_reg.rs1 = 0;
      idex_reg.rs2 = 0;
      break;

    case 0x17: // AUIPC
    case 0x37: // LUI
      idex_reg.rd = instr.utype.rd;
       idex_reg.rs1 = 0;
      idex_reg.rs2 = 0;
      break;

    default:
      break;
  }
  #ifdef DEBUG_CYCLE
  printf("[ID ]: Instruction [%08x]@[%08x]: ", ifid_reg.instr_bits, ifid_reg.instr_addr);
  decode_instruction(ifid_reg.instr_bits);
#endif
  return idex_reg;
}

/**
 * STAGE  : stage_execute
 * output : exmem_reg_t
 **/ 
exmem_reg_t stage_execute(idex_reg_t idex_reg, pipeline_wires_t* pwires_p)
{
    exmem_reg_t exmem_reg = {0};
    exmem_reg.data2 = idex_reg.data2;
    uint32_t alu_control = gen_alu_control(idex_reg);
    int32_t alu_input1 = idex_reg.data1;
    int32_t alu_input2 = 0;
    Instruction instr = idex_reg.instr;


alu_input1 = idex_reg.data1;

// ALU Input 2 depends on alu_src (immediate or register)
if (idex_reg.alu_src) {
  if (instr.opcode == 0x13) {
    uint32_t funct3 = instr.itype.funct3;
    uint32_t imm_hi = (instr.itype.imm >> 5) & 0x7F;
    if ((funct3 == 0x1 && imm_hi == 0x00) || 
        (funct3 == 0x5 && (imm_hi == 0x00 || imm_hi == 0x20))) {
      alu_input2 = instr.itype.imm & 0x1F;  // shift amount
    } else {
      alu_input2 = idex_reg.imm;
    }
  } else {
    alu_input2 = idex_reg.imm;
  }
} else {
  alu_input2 = idex_reg.data2;  // rs2
}

// ======= FORWARDING OVERRIDE SECTION ======= //
// Apply forwarding only *after* computing alu_input1 and alu_input2 normally

switch (pwires_p->forwardA) {
  case 0b10: alu_input1 = pwires_p->exmem_forward_val; break;
  case 0b01: alu_input1 = pwires_p->memwb_forward_val; break;
  default: break;
}

// For alu_input2, only override if alu_src == 0 (i.e., we’re using rs2)
if (!idex_reg.alu_src) {
  switch (pwires_p->forwardB) {
    case 0b10: alu_input2 = pwires_p->exmem_forward_val; break;
    case 0b01: alu_input2 = pwires_p->memwb_forward_val; break;
    default: break;
  }
}


int32_t forwarded_rs2 = idex_reg.data2;

if (instr.opcode == 0x23) { //store case only
  switch (pwires_p->forwardB) {
    case 0b10: forwarded_rs2 = pwires_p->exmem_forward_val; break; // we can use this if the next instruction right after is store
    case 0b01: forwarded_rs2 = pwires_p->memwb_forward_val; break;// if we have a cycle in between
    default: break; // keep original
  }
}

exmem_reg.data2 = forwarded_rs2;

uint32_t result = 0;
uint32_t pc_branch_target = 0;
if (instr.opcode == 0x6F) { // jal
    result = idex_reg.instr_addr + 4;
    pc_branch_target = idex_reg.instr_addr + idex_reg.imm; 
} else if((instr.opcode == 0x67)){ //jalr
  result = idex_reg.instr_addr + 4;
  pc_branch_target = (alu_input1 + idex_reg.imm) & ~1; 
} else {
    result = execute_alu((uint32_t)alu_input1, (uint32_t)alu_input2, alu_control);
     pc_branch_target = idex_reg.instr_addr + idex_reg.imm;
}


    exmem_reg.instr = idex_reg.instr;
    exmem_reg.instr_addr = idex_reg.instr_addr;
    exmem_reg.result = result;
    exmem_reg.zero = (result == 0);
    exmem_reg.zero_negated = (result != 0);
    exmem_reg.pc_branch_target = pc_branch_target;

    exmem_reg.mem_read    = idex_reg.mem_read;
    exmem_reg.mem_write   = idex_reg.mem_write;
    exmem_reg.branch      = idex_reg.branch;
    exmem_reg.reg_write   = idex_reg.reg_write;
    exmem_reg.mem_to_reg  = idex_reg.mem_to_reg;
    exmem_reg.rd          = idex_reg.rd;



#ifdef DEBUG_CYCLE
    printf("[EX ]: Instruction [%08x]@[%08x]: ", idex_reg.instr.bits, idex_reg.instr_addr);
    decode_instruction(idex_reg.instr.bits);
#endif

    return exmem_reg;
}

/**
 * STAGE  : stage_mem
 * output : memwb_reg_t
 **/ 
memwb_reg_t stage_mem(exmem_reg_t exmem_reg, pipeline_wires_t* pwires_p, Byte* memory_p, Cache* cache_p)
{
  memwb_reg_t memwb_reg = {0};
  memwb_reg.instr = exmem_reg.instr;
  memwb_reg.instr_addr = exmem_reg.instr_addr;


  // Handle memory read
  if (exmem_reg.mem_read) {
  Word mem_data = 0;
  Byte b0 = memory_p[exmem_reg.result];
  Byte b1 = memory_p[exmem_reg.result + 1];
  Byte b2 = memory_p[exmem_reg.result + 2];
  Byte b3 = memory_p[exmem_reg.result + 3];

  switch (exmem_reg.instr.itype.funct3) {
    case 0x0: // LB
      mem_data = sign_extend_number(b0, 8);
      break;
    case 0x1: // LH
      mem_data = sign_extend_number((b1 << 8) | b0, 16);
      break;
    case 0x2: // LW
      mem_data = (b3 << 24) | (b2 << 16) | (b1 << 8) | b0;
      break;
    case 0x4: // LBU
      mem_data = b0;
      break;
    case 0x5: // LHU
      mem_data = (b1 << 8) | b0;
      break;
    default:
      mem_data = 0;
  }

  pwires_p->mem_data = mem_data;
  memwb_reg.data = mem_data;
}

  // Handle memory write
  if (exmem_reg.mem_write) {
    Word value = exmem_reg.data2;
    for (int i = 0; i < 4; ++i) {
      memory_p[exmem_reg.result + i] = (value >> (8 * i)) & 0xFF;
    }
  }

  switch (exmem_reg.instr.opcode) {
    case 0x63: { // Branch
      if (exmem_reg.branch && gen_branch(exmem_reg)) {
        pwires_p->pcsrc = true;
        pwires_p->pc_src1 = exmem_reg.pc_branch_target;
       #ifdef PRINT_STATS
       pwires_p->flush = true;
       #endif
        branch_counter++;
      }
      break;
    }

    case 0x6f: // JAL
      pwires_p->pcsrc = true;
      pwires_p->pc_src1 = exmem_reg.pc_branch_target;
      #ifdef PRINT_STATS
       pwires_p->flush = true;
       #endif
       branch_counter++;
      break;

    case 0x67: // JALR (if supported)
      pwires_p->pcsrc = true;
      pwires_p->pc_src1 = exmem_reg.pc_branch_target;
       #ifdef PRINT_STATS
       pwires_p->flush = true;
       #endif
       branch_counter++;
      break;

    default:
      pwires_p->pcsrc = false;
      #ifdef PRINT_STATS
       pwires_p->flush = false;
       #endif
      break;
  }
  memwb_reg.instr = exmem_reg.instr;
  memwb_reg.instr_addr = exmem_reg.instr_addr;  
  memwb_reg.rd = exmem_reg.rd;
  memwb_reg.reg_write = exmem_reg.reg_write;
  memwb_reg.mem_to_reg = exmem_reg.mem_to_reg;
  memwb_reg.alu_result = exmem_reg.result;
  #ifdef DEBUG_CYCLE
  printf("[MEM]: Instruction [%08x]@[%08x]: ", exmem_reg.instr.bits, exmem_reg.instr_addr);
  decode_instruction(exmem_reg.instr.bits);
#endif
  return memwb_reg;
}

/**
 * STAGE  : stage_writeback
 * output : nothing - The state of the register file may be changed
 **/ 
void stage_writeback(memwb_reg_t memwb_reg, pipeline_wires_t* pwires_p, regfile_t* regfile_p)
{
  if (memwb_reg.reg_write && memwb_reg.rd != 0) {
    uint32_t value;

    if (memwb_reg.instr.opcode == 0x6F || memwb_reg.instr.opcode == 0x67) {
      value = memwb_reg.instr_addr + 4;
    } else {
      // Normal case
      value = memwb_reg.mem_to_reg ? memwb_reg.data : memwb_reg.alu_result;
    }

    regfile_p->R[memwb_reg.rd] = value;
    pwires_p->write_data = value;
  }

#ifdef DEBUG_CYCLE
  printf("[WB ]: Instruction [%08x]@[%08x]: ", memwb_reg.instr.bits, memwb_reg.instr_addr);
  decode_instruction(memwb_reg.instr.bits);
#endif
}

///////////////////////////////////////////////////////////////////////////////

/** 
 * excite the pipeline with one clock cycle
 **/
void cycle_pipeline(regfile_t* regfile_p, Byte* memory_p, Cache* cache_p, pipeline_regs_t* pregs_p, pipeline_wires_t* pwires_p, bool* ecall_exit)
{
  #ifdef DEBUG_CYCLE
  printf("v==============");
  printf("Cycle Counter = %5ld", total_cycle_counter);
  printf("==============v\n\n");
  #endif

  // process each stage

  /* Output               |    Stage      |       Inputs  */
  pregs_p->ifid_preg.inp  = stage_fetch     (pwires_p, regfile_p, memory_p);
  detect_hazard(pregs_p, pwires_p, regfile_p);
  pregs_p->idex_preg.inp  = stage_decode    (pregs_p->ifid_preg.out, pwires_p, regfile_p);
  
  gen_forward(pregs_p, pwires_p);

  pregs_p->exmem_preg.inp = stage_execute   (pregs_p->idex_preg.out, pwires_p);

  pregs_p->memwb_preg.inp = stage_mem       (pregs_p->exmem_preg.out, pwires_p, memory_p, cache_p);

                            stage_writeback (pregs_p->memwb_preg.out, pwires_p, regfile_p);

    
    detect_controlHazard(pregs_p, pwires_p,regfile_p);
  
      
    pwires_p->pc_src0 = regfile_p->PC + 4;  
    regfile_p->PC = pwires_p->pcsrc ? pwires_p->pc_src1 : pwires_p->pc_src0;



  // update all the output registers for the next cycle from the input registers in the current cycle
  pregs_p->ifid_preg.out  = pregs_p->ifid_preg.inp;
  pregs_p->idex_preg.out  = pregs_p->idex_preg.inp;
  pregs_p->exmem_preg.out = pregs_p->exmem_preg.inp;
  pregs_p->memwb_preg.out = pregs_p->memwb_preg.inp;

  /////////////////// NO CHANGES BELOW THIS ARE REQUIRED //////////////////////

  // increment the cycle
  total_cycle_counter++;

  #ifdef DEBUG_REG_TRACE
  print_register_trace(regfile_p);
  #endif

  /**
   * check ecall condition
   * To do this, the value stored in R[10] (a0 or x10) should be 10.
   * Hence, the ecall condition is checked by the existence of following
   * two instructions in sequence:
   * 1. <instr>  x10, <val1>, <val2> 
   * 2. ecall
   * 
   * The first instruction must write the value 10 to x10.
   * The second instruction is the ecall (opcode: 0x73)
   * 
   * The condition checks whether the R[10] value is 10 when the
   * `memwb_reg.instr.opcode` == 0x73 (to propagate the ecall)
   * 
   * If more functionality on ecall needs to be added, it can be done
   * by adding more conditions on the value of R[10]
   */
  if( (pregs_p->memwb_preg.out.instr.bits == 0x00000073) &&
      (regfile_p->R[10] == 10) )
  {
    *(ecall_exit) = true;
  }
} 