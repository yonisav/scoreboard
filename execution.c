#include "simulator.h"

#include <assert.h>
#include <float.h>
#include <string.h>

/* Memory contains the bit representation of single-precision values. */
_Static_assert(sizeof(float) == sizeof(uint32_t), "32-bit float required");
_Static_assert(FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128,
               "IEEE single precision required");

static float word_to_float(uint32_t word)
{
    float value;
    memcpy(&value, &word, sizeof(value));
    return value;
}

static uint32_t float_to_word(float value)
{
    uint32_t word;
    memcpy(&word, &value, sizeof(word));
    return word;
}

static bool is_memory_op(Opcode opcode)
{
    return opcode == OP_LD || opcode == OP_ST;
}

/* Reserve a memory address from Issue until the unit is released.
 * Multiple loads may access the same address, but a store is exclusive.
 */
bool memory_can_issue(const Machine *m, Instruction inst)
{
    if (!is_memory_op(inst.opcode))
        return true;

    for (int i = 0; i < m->total_units; ++i) {
        const FunctionalUnit *u = &m->units[i];
        if (u->state == FU_FREE || !is_memory_op(u->inst.opcode))
            continue;
        if (u->inst.imm == inst.imm
            && (u->inst.opcode == OP_ST || inst.opcode == OP_ST))
            return false;
    }
    return true;
}

static float calculate_result(const Machine *m, const FunctionalUnit *u)
{
    switch (u->inst.opcode) {
    case OP_LD:
        return word_to_float(m->memory[u->inst.imm]);
    case OP_ST:
        return u->Vk;
    case OP_ADD:
        return u->Vj + u->Vk;
    case OP_SUB:
        return u->Vj - u->Vk;
    case OP_MUL:
        return u->Vj * u->Vk;
    case OP_DIV:
        return u->Vj / u->Vk;
    default:
        assert(false);
        return 0.0f;
    }
}

void execute_cycle(Machine *m)
{
    for (int i = 0; i < m->total_units; ++i) {
        FunctionalUnit *u = &m->units[i];
        if (u->state != FU_EXECUTING)
            continue;

        assert(u->remaining_cycles > 0);
        --u->remaining_cycles;

        if (u->remaining_cycles == 0) {
            u->result = calculate_result(m, u);
            m->traces[u->trace_index].exec_end_cycle = m->cycle;
            u->state = FU_WAIT_WRITE;
        }
    }
}

/* Write Result changes architectural data but not scoreboard bookkeeping. */
void commit_result(Machine *m, int unit_id)
{
    const FunctionalUnit *u = &m->units[unit_id];

    if (u->inst.opcode == OP_ST) {
        m->memory[u->inst.imm] = float_to_word(u->result);
    } else {
        assert(u->Fi >= 0 && u->Fi < NUM_REGS);
        m->registers[u->Fi] = u->result;
    }
}
