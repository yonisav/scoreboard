#include "scoreboard.h"
#include "simulator.h"

#include <assert.h>
#include <string.h>

/* Reset only the instruction-dependent fields; keep the configured identity. */
static void reset_unit(FunctionalUnit *u)
{
    u->state = FU_FREE;
    memset(&u->inst, 0, sizeof(u->inst));
    u->Fi = u->Fj = u->Fk = INVALID_ID;
    u->Qj = u->Qk = INVALID_ID;
    u->Rj = u->Rk = false;
    u->Vj = u->Vk = u->result = 0.0f;
    u->remaining_cycles = 0;
    u->trace_index = INVALID_ID;
}

static int destination(const Instruction *inst)
{
    /* ST and HALT do not reserve a destination register. */
    return inst->opcode == OP_ST || inst->opcode == OP_HALT
        ? INVALID_ID : inst->dst;
}

/* Capture the current producer before the new instruction reserves Fi.
 * In particular, ADD F1,F1,F2 must not depend on its own result.
 */
static void capture_source(const Machine *m, int reg, int *q, bool *r)
{
    *q = reg == INVALID_ID ? INVALID_ID : m->reg_result[reg];
    *r = reg != INVALID_ID && *q == INVALID_ID;
}

void scoreboard_init(Machine *m)
{
    int i;
    for (i = 0; i < NUM_REGS; ++i)
        m->reg_result[i] = INVALID_ID;
    for (i = 0; i < m->total_units; ++i)
        reset_unit(&m->units[i]);
    m->trace_count = 0;
}

int scoreboard_plan_issue(const Machine *m)
{
    const Instruction *inst;
    int dst;
    int i;

    if (m->halt_issued)
        return INVALID_ID;
    inst = queue_peek(m);
    if (inst == NULL)
        return INVALID_ID;
    if (inst->opcode == OP_HALT)
        return ISSUE_HALT;

    /* WAW: an outstanding writer already owns the destination. */
    dst = destination(inst);
    if (dst != INVALID_ID && m->reg_result[dst] != INVALID_ID)
        return INVALID_ID;

    /* Partner B implements the read-only, address-based conflict check. */
    if ((inst->opcode == OP_LD || inst->opcode == OP_ST)
        && !memory_can_issue(m, *inst))
        return INVALID_ID;

    /* Structural hazard: choose the first free unit of the requested type.
     * Allocate each type's units in ascending instance-number order.
     */
    for (i = 0; i < m->total_units; ++i) {
        if (m->units[i].type == inst->opcode
            && m->units[i].state == FU_FREE)
            return i;
    }
    return INVALID_ID;
}

static bool operand_ready(int reg, int producer, bool ready)
{
    return reg == INVALID_ID || (producer == INVALID_ID && ready);
}

bool scoreboard_can_read(const Machine *m, int unit_id)
{
    const FunctionalUnit *u;
    if (unit_id < 0 || unit_id >= m->total_units)
        return false;
    u = &m->units[unit_id];
    return u->state == FU_WAIT_OPERANDS
        && m->traces[u->trace_index].issue_cycle < m->cycle
        && operand_ready(u->Fj, u->Qj, u->Rj)
        && operand_ready(u->Fk, u->Qk, u->Rk);
}

bool scoreboard_can_write(const Machine *m, int unit_id)
{
    const FunctionalUnit *u;
    int i;

    if (unit_id < 0 || unit_id >= m->total_units)
        return false;
    u = &m->units[unit_id];
    if (u->state != FU_WAIT_WRITE)
        return false;
    assert(u->trace_index >= 0 && u->trace_index < m->trace_count);

    /* Enforce the next-cycle Write rule even if called out of phase. */
    if (m->traces[u->trace_index].exec_end_cycle < 0
        || m->traces[u->trace_index].exec_end_cycle >= m->cycle
        || m->traces[u->trace_index].write_cycle != INVALID_ID)
        return false;

    /* ST has no register destination, hence no register WAR hazard. */
    if (u->Fi == INVALID_ID)
        return true;

    /* WAR: writing Fi would destroy an old value still needed by an
     * older instruction. With sequential PCs and in-order Issue, lower PC
     * means older. R=true means the operand is ready but not yet latched.
     */
    for (i = 0; i < m->total_units; ++i) {
        const FunctionalUnit *reader = &m->units[i];
        if (reader->state == FU_FREE || reader->inst.pc >= u->inst.pc)
            continue;
        if ((reader->Fj == u->Fi && reader->Rj)
            || (reader->Fk == u->Fi && reader->Rk))
            return false;
    }
    return true;
}

void scoreboard_issue(Machine *m, int unit_id)
{
    Instruction inst;
    FunctionalUnit *u;
    InstructionTrace *t;
    bool popped;

    assert(unit_id == ISSUE_HALT
        || (unit_id >= 0 && unit_id < m->total_units));

    /* Issue was planned using the state at the beginning of the cycle. */
    popped = queue_pop(m, &inst);
    assert(popped);
    if (!popped)
        return;

    if (unit_id == ISSUE_HALT) {
        assert(inst.opcode == OP_HALT);
        m->fetch_stopped = true;
        m->halt_issued = true;
        return;
    }

    u = &m->units[unit_id];
    assert(u->state == FU_FREE && u->type == inst.opcode);
    assert(m->trace_count < MEM_SIZE);
    reset_unit(u);
    u->inst = inst;
    u->state = FU_WAIT_OPERANDS;
    u->Fi = destination(&inst);

    /* LD has no register source; ST uses SRC1 only. */
    if (inst.opcode != OP_LD) {
        if (inst.opcode != OP_ST)
            u->Fj = inst.src0;
        u->Fk = inst.src1;
    }

    capture_source(m, u->Fj, &u->Qj, &u->Rj);
    capture_source(m, u->Fk, &u->Qk, &u->Rk);

    if (u->Fi != INVALID_ID) {
        assert(m->reg_result[u->Fi] == INVALID_ID);
        m->reg_result[u->Fi] = unit_id;
    }

    /* Allocate trace records at Issue, not completion. */
    u->trace_index = m->trace_count++;
    t = &m->traces[u->trace_index];
    t->instruction = inst.raw;
    t->pc = inst.pc;
    t->unit_id = unit_id;
    t->issue_cycle = m->cycle;
    t->read_cycle = INVALID_ID;
    t->exec_end_cycle = INVALID_ID;
    t->write_cycle = INVALID_ID;
}

void scoreboard_read(Machine *m, int unit_id)
{
    FunctionalUnit *u = &m->units[unit_id];

    assert(scoreboard_can_read(m, unit_id));
    assert(m->traces[u->trace_index].issue_cycle < m->cycle);
    assert(u->latency > 0);

    /* Read old architectural values before any approved Writes occur. */
    if (u->Fj != INVALID_ID)
        u->Vj = m->registers[u->Fj];
    if (u->Fk != INVALID_ID)
        u->Vk = m->registers[u->Fk];
    u->Rj = false;
    u->Rk = false;
    u->remaining_cycles = u->latency;
    u->state = FU_EXECUTING;
    m->traces[u->trace_index].read_cycle = m->cycle;
}

void scoreboard_write(Machine *m, int unit_id)
{
    FunctionalUnit *u = &m->units[unit_id];
    InstructionTrace *t = &m->traces[u->trace_index];
    int i;

    /* Do not re-plan WAR here: Reads have already changed R flags.
     * The caller must apply only the approved start-of-cycle decisions.
     */
    assert(u->state == FU_WAIT_WRITE);
    assert(t->exec_end_cycle >= 0 && t->exec_end_cycle < m->cycle);
    assert(t->write_cycle == INVALID_ID);

    commit_result(m, unit_id);

    if (u->Fi != INVALID_ID) {
        assert(m->reg_result[u->Fi] == unit_id);
        m->reg_result[u->Fi] = INVALID_ID;

        /* No CDB bandwidth restriction: notify every dependent operand.
         * Include instructions issued earlier in THIS cycle.
         */
        for (i = 0; i < m->total_units; ++i) {
            FunctionalUnit *consumer = &m->units[i];
            if (consumer->state == FU_FREE)
                continue;
            if (consumer->Qj == unit_id) {
                consumer->Qj = INVALID_ID;
                consumer->Rj = true;
            }
            if (consumer->Qk == unit_id) {
                consumer->Qk = INVALID_ID;
                consumer->Rk = true;
            }
        }
    }
    t->write_cycle = m->cycle;

    /* Preserve the completed unit until its final Busy trace is emitted. */
}

void scoreboard_release(Machine *m, int unit_id)
{
    FunctionalUnit *u = &m->units[unit_id];
    assert(u->state == FU_WAIT_WRITE);
    assert(m->traces[u->trace_index].write_cycle == m->cycle);
    reset_unit(u);
}
