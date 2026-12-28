#ifndef INSTRUCTION_H   
#define INSTRUCTION_H

#include <stdbool.h>
#include "decoder.h"

#define IQ_SIZE 16

typedef struct {
    DecodedInst buffer[IQ_SIZE];
    int head;   
    int tail;   
    int count;  
} InstructionQueue;

void iq_init(InstructionQueue* q);

bool iq_is_empty(const InstructionQueue* q);
bool iq_is_full(const InstructionQueue* q);

/* inserts an instruction at the end of the queue. returns true on success, false if the queue is full. */
bool iq_push(InstructionQueue* q, DecodedInst inst);

/* returns pointer to the first instruction, returns NULL when the queue is empty. */
const DecodedInst* iq_peek(const InstructionQueue* q);

/* removes the instruction at the front of the queue (called only after a successful Issue). */ 
void iq_pop(InstructionQueue* q);

#endif /* Instruction */
