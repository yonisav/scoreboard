#include "Instructions.h"
#include <stddef.h>
#include <string.h>

void iq_init(InstructionQueue* q) {
    if (!q) return;
    memset(q, 0, sizeof(*q));
}

bool iq_is_empty(const InstructionQueue* q) {
    return (!q || q->count == 0);
}

bool iq_is_full(const InstructionQueue* q) {
    return (!q || q->count >= IQ_SIZE);
}

bool iq_push(InstructionQueue* q, DecodedInst inst) {
    if (!q || iq_is_full(q)) {
        return false;
    }
    q->buffer[q->tail] = inst;
    q->tail = (q->tail + 1) % IQ_SIZE;
    q->count++;
    return true;
}

const DecodedInst* iq_peek(const InstructionQueue* q) {
    if (!q || iq_is_empty(q)) {
        return NULL;
    }
    return &q->buffer[q->head];
}

void iq_pop(InstructionQueue* q) {
    if (!q || iq_is_empty(q)) {
        return;
    }
    q->head = (q->head + 1) % IQ_SIZE;
    q->count--;
}