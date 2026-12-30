#include "Instructions.h"
#include <stddef.h>

/* The queue is empty when queue_count is zero.
 * Machine initialization sets queue_head and queue_count to zero.
 */
bool queue_push(Machine *m, Instruction inst)
{
    int tail;
    if (!m || m->queue_count >= QUEUE_SIZE)
        return false;

    tail = (m->queue_head + m->queue_count) % QUEUE_SIZE;
    m->queue[tail] = inst;
    ++m->queue_count;
    return true;
}

const Instruction *queue_peek(const Machine *m)
{
    if (!m || m->queue_count == 0)
        return NULL;
    return &m->queue[m->queue_head];
}

bool queue_pop(Machine *m, Instruction *out)
{
    if (!m || !out || m->queue_count == 0)
        return false;

    *out = m->queue[m->queue_head];
    m->queue_head = (m->queue_head + 1) % QUEUE_SIZE;
    --m->queue_count;
    return true;
}
