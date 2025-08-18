#ifndef __PIPELINE_H__
#define __PIPELINE_H__
#define DEBUG_CYCLE
#define DEBUG_REG_TRACE

#include "config.h"
#include "types.h"
#include "cache.h"
#include <stdbool.h>

///////////////////////////////////////////////////////////////////////////////
/// Functionality
///////////////////////////////////////////////////////////////////////////////

extern simulator_config_t sim_config;
extern uint64_t miss_count;
extern uint64_t hit_count;
extern uint64_t total_cycle_counter;
extern uint64_t stall_counter;
extern uint64_t branch_counter;
extern uint64_t fwd_exex_counter;
extern uint64_t fwd_exmem_counter;
extern uint64_t mem_access_counter;
///////////////////////////////////////////////////////////////////////////////
/// RISC-V Pipeline Register Types
///////////////////////////////////////////////////////////////////////////////
typedef struct
{
  Instruction instr;
  uint32_t    instr_addr;
  uint32_t    instr_bits;  // <-- ADDED: raw instruction bits for debug printing
  uint32_t    instr_raw;
} ifid_reg_t;



typedef struct
{
  Instruction instr;
  uint32_t    instr_addr;
  uint32_t alu_result;  // EX result
  uint32_t data;        // data from memory
  uint32_t rd;          // destination reg
  int result;
  bool reg_write;       // write to regfile?
  bool mem_to_reg;      // choose between mem_data vs ALU
} memwb_reg_t;
typedef struct
{

  Instruction instr;
  uint32_t    instr_addr;
  int32_t data1;
  int32_t data2;
  int32_t imm;
  uint32_t rd;
  uint8_t rs1;
  uint8_t rs2;
  uint8_t alu_op;
  bool alu_src;
  bool mem_read;
  bool mem_write;
  bool branch;
  bool reg_write;
  bool mem_to_reg;
}idex_reg_t;

typedef struct
{
    int32_t data2;
    Instruction instr;
    uint32_t instr_addr;
    int result;
    bool zero;
    bool zero_negated;
    uint32_t pc_branch_target;

    // Control signals
    bool mem_read;
    bool mem_write;
    bool branch;
    bool reg_write;
    bool mem_to_reg;

    uint32_t rd;
} exmem_reg_t;


///////////////////////////////////////////////////////////////////////////////
/// Register types with input and output variants for simulator
///////////////////////////////////////////////////////////////////////////////

typedef struct
{
  ifid_reg_t inp;
  ifid_reg_t out;
}ifid_reg_pair_t;

typedef struct
{
  idex_reg_t inp;
  idex_reg_t out;
}idex_reg_pair_t;

typedef struct
{
  exmem_reg_t inp;
  exmem_reg_t out;
}exmem_reg_pair_t;

typedef struct
{
  memwb_reg_t inp;
  memwb_reg_t out;
}memwb_reg_pair_t;

///////////////////////////////////////////////////////////////////////////////
/// Functional pipeline requirements
///////////////////////////////////////////////////////////////////////////////

typedef struct
{
  ifid_reg_pair_t  ifid_preg;
  idex_reg_pair_t  idex_preg;
  exmem_reg_pair_t exmem_preg;
  memwb_reg_pair_t memwb_preg;
}pipeline_regs_t;

typedef struct
{
  bool ecall_received;
  bool stall;
  bool flush;
  int32_t exmem_forward_val;    // value from EXMEM.result
  int32_t memwb_forward_val;
   uint8_t forwardA;
   uint8_t forwardB;
  bool   pcsrc;
  uint32_t  pc_src0;
  uint32_t  pc_src1;
    // Write-back signals (used in WB stage)
  bool      reg_write;    // enable writing to regfile
  bool      mem_to_reg;   // choose between ALU result or memory data

  // Memory stage signals
  bool      mem_read;
  bool      mem_write;

  // Branch control
  bool      branch;       // controls whether we consider branching

  // ALU control signals
  bool      alu_src;      // select immediate vs register
  uint8_t   alu_op;       // ALUOp (2 bits typically)

  // Data signals
  uint8_t   rd;           // destination register
  uint32_t  alu_result;   // ALU output
  uint32_t  mem_data;     // data read from memory
  uint32_t  write_data;   // data to be written back to regfile
  /**
   * Add other fields here
   */
}pipeline_wires_t;


///////////////////////////////////////////////////////////////////////////////
/// Function definitions for different stages
///////////////////////////////////////////////////////////////////////////////

/**
 * output : ifid_reg_t
 **/ 
ifid_reg_t stage_fetch(pipeline_wires_t* pwires_p, regfile_t* regfile_p, Byte* memory_p);

/**
 * output : idex_reg_t
 **/ 
idex_reg_t stage_decode(ifid_reg_t ifid_reg, pipeline_wires_t* pwires_p, regfile_t* regfile_p);

/**
 * output : exmem_reg_t
 **/ 
exmem_reg_t stage_execute(idex_reg_t idex_reg, pipeline_wires_t* pwires_p);

/**
 * output : memwb_reg_t
 **/ 
memwb_reg_t stage_mem(exmem_reg_t exmem_reg, pipeline_wires_t* pwires_p, Byte* memory, Cache* cache_p);

/**
 * output : write_data
 **/ 
void stage_writeback(memwb_reg_t memwb_reg, pipeline_wires_t* pwires_p, regfile_t* regfile_p);

void cycle_pipeline(regfile_t* regfile_p, Byte* memory_p, Cache* cache_p, pipeline_regs_t* pregs_p, pipeline_wires_t* pwires_p, bool* ecall_exit);

void bootstrap(pipeline_wires_t* pwires_p, pipeline_regs_t* pregs_p, regfile_t* regfile_p);

void detect_controlHazard(pipeline_regs_t* pregs_p, pipeline_wires_t* pwires_p, regfile_t* regfile_p);
#endif  // __PIPELINE_H__