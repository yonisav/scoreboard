#ifndef DECODER_H
#define DECODER_H

#include <stdint.h>

typedef enum {
    OP_LD = 0,
    OP_ST = 1,
    OP_ADD = 2,
    OP_SUB = 3,
    OP_MULT = 4,
    OP_DIV = 5,
    OP_HALT = 6
} Opcode;

typedef struct {
    uint32_t raw;   /* the raw instruction as read from memory (for printing in traceinst.txt) */
    int pc;         /* the address of the instruction in memory (0, 1, 2...) */
    Opcode opcode;
    int dst;
    int src0;
    int src1;
    int imm;
} DecodedInst;

/* decodes a 32-bit raw instruction word into its fields */
DecodedInst decode_instruction(uint32_t raw, int pc);

#endif /* DECODER_H */
