#ifndef SCOREBOARD_COMMON_H
#define SCOREBOARD_COMMON_H

#include <stdbool.h>
#include <stdint.h>

#define NUM_REGS 16
#define MEM_SIZE 4096
#define QUEUE_SIZE 16
#define NUM_FU_TYPES 6
#define UNIT_NAME_SIZE 32
#define INVALID_ID (-1)
#define ISSUE_HALT (-2)

/* Values match bits 27:24 of the instruction. */
typedef enum {
    OP_LD   = 0,
    OP_ST   = 1,
    OP_ADD  = 2,
    OP_SUB  = 3,
    OP_MUL  = 4,
    OP_DIV  = 5,
    OP_HALT = 6
} Opcode;

typedef struct {
    uint32_t raw;
    int pc;
    Opcode opcode;
    int dst;
    int src0;
    int src1;
    int imm;
} Instruction;

typedef enum {
    FU_FREE = 0,
    FU_WAIT_OPERANDS,
    FU_EXECUTING,
    FU_WAIT_WRITE
} FUState;

typedef struct {
    int id;                    /* Index into Machine.units. */
    char name[UNIT_NAME_SIZE];  /* LD0, ST0, ADD0, MUL0, ... */
    Opcode type;
    int latency;               /* Configured execution length. */

    FUState state;
    Instruction inst;
    int Fi, Fj, Fk;            /* Register indices, or INVALID_ID. */
    int Qj, Qk;                /* Producer IDs, or INVALID_ID. */
    bool Rj, Rk;               /* Needed, available, not yet read. */
    float Vj, Vk;              /* Latched operand values. */
    float result;
    int remaining_cycles;
    int trace_index;           /* Index into Machine.traces. */
} FunctionalUnit;

typedef struct {
    int num_units[NUM_FU_TYPES];  /* Indexed by Opcode, not HALT. */
    int delay[NUM_FU_TYPES];
    char trace_unit[UNIT_NAME_SIZE];
} Config;

typedef struct {
    uint32_t instruction;
    int pc;
    int unit_id;
    int issue_cycle;
    int read_cycle;
    int exec_end_cycle;
    int write_cycle;
} InstructionTrace;

typedef struct {
    Config config;
    uint32_t memory[MEM_SIZE];
    float registers[NUM_REGS];
    int reg_result[NUM_REGS];   /* Producer IDs, or INVALID_ID. */

    Instruction queue[QUEUE_SIZE];
    int queue_head;
    int queue_count;

    FunctionalUnit *units;     /* Dynamically allocated array. */
    int total_units;
    int trace_unit_id;

    InstructionTrace traces[MEM_SIZE];
    int trace_count;

    int pc;                    /* Word address of next fetch. */
    int cycle;                 /* Starts at zero. */
    bool fetch_stopped;
    bool halt_issued;
} Machine;

#endif
