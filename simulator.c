#define _CRT_SECURE_NO_WARNINGS
#include "simulator.h"
#include "scoreboard.h"
#include "io.h"

#include <inttypes.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static const char *const unit_prefix[NUM_FU_TYPES] = {
    "LD", "ST", "ADD", "SUB", "MUL", "DIV"
};

int machine_init(Machine *m, const Config *config)
{
    int total = 0;
    int id = 0;

    if (!m || !config)
        return -1;
    Config cfg = *config;
    memset(m, 0, sizeof(*m));
    m->config = cfg;
    m->trace_unit_id = INVALID_ID;

    /* Check counts and latencies before allocating the functional units. */
    for (int op = 0; op < NUM_FU_TYPES; ++op) {
        int count = cfg.num_units[op];
        if (count < 0 || count > INT_MAX - total
            || (count > 0 && cfg.delay[op] <= 0))
            return -1;
        total += count;
    }
    if (total == 0 || (size_t)total > SIZE_MAX / sizeof(FunctionalUnit))
        return -1;

    m->units = calloc((size_t)total, sizeof(*m->units));
    if (!m->units)
        return -1;
    m->total_units = total;

    for (int op = 0; op < NUM_FU_TYPES; ++op) {
        for (int n = 0; n < cfg.num_units[op]; ++n) {
            FunctionalUnit *u = &m->units[id];
            u->id = id;
            u->type = (Opcode)op;
            u->latency = cfg.delay[op];
            snprintf(u->name, sizeof(u->name), "%s%d", unit_prefix[op], n);
            if (strcmp(u->name, cfg.trace_unit) == 0)
                m->trace_unit_id = id;
            ++id;
        }
    }
    if (m->trace_unit_id == INVALID_ID) {
        fprintf(stderr, "Unknown trace unit: %s\n", cfg.trace_unit);
        machine_destroy(m);
        return -1;
    }

    for (int i = 0; i < NUM_REGS; ++i)
        m->registers[i] = (float)i;
    scoreboard_init(m);
    return 0;
}

void machine_destroy(Machine *m)
{
    if (!m)
        return;
    free(m->units);
    m->units = NULL;
    m->total_units = 0;
}

void fetch_instruction(Machine *m)
{
    if (m->fetch_stopped || m->queue_count == QUEUE_SIZE)
        return;
    if (m->pc >= MEM_SIZE) {
        m->fetch_stopped = true;
        return;
    }

    Instruction inst = decode_instruction(m->memory[m->pc], m->pc);
    if (queue_push(m, inst)) {
        ++m->pc;
        if (inst.opcode == OP_HALT)
            m->fetch_stopped = true;
    }
}

static bool all_units_free(const Machine *m)
{
    for (int i = 0; i < m->total_units; ++i)
        if (m->units[i].state != FU_FREE)
            return false;
    return true;
}

static void report_stall(const Machine *m)
{
    fprintf(stderr, "No progress at cycle %d (PC=%d, queue=%d, HALT=%d)\n",
            m->cycle, m->pc, m->queue_count, (int)m->halt_issued);
    for (int i = 0; i < m->total_units; ++i) {
        const FunctionalUnit *u = &m->units[i];
        if (u->state != FU_FREE)
            fprintf(stderr,
                    "%s state=%d Fi=%d Fj=%d Fk=%d Qj=%d Qk=%d Rj=%d Rk=%d remaining=%d\n",
                    u->name, (int)u->state, u->Fi, u->Fj, u->Fk, u->Qj,
                    u->Qk, (int)u->Rj, (int)u->Rk, u->remaining_cycles);
    }
}

int run_simulator(Machine *m, FILE *traceunit_out)
{
    if (!m || !traceunit_out || m->total_units <= 0)
        return -1;

    bool *read_plan = calloc((size_t)m->total_units, sizeof(*read_plan));
    bool *write_plan = calloc((size_t)m->total_units, sizeof(*write_plan));
    int status = -1;
    if (!read_plan || !write_plan)
        goto cleanup;

    while (!m->halt_issued || !all_units_free(m)) {
        bool progress = false;

        /* No HALT or a request for an unconfigured unit must not loop forever. */
        const Instruction *head = queue_peek(m);
        if (head && (unsigned)head->opcode > OP_HALT) {
            fprintf(stderr, "Invalid opcode at PC %d\n", head->pc);
            goto cleanup;
        }
        if (head && head->opcode != OP_HALT
            && m->config.num_units[head->opcode] == 0) {
            fprintf(stderr, "No functional unit configured for PC %d\n", head->pc);
            goto cleanup;
        }

        /* PLAN: all eligibility decisions see the same start-of-cycle state. */
        int issue_plan = scoreboard_plan_issue(m);
        for (int i = 0; i < m->total_units; ++i) {
            read_plan[i] = scoreboard_can_read(m, i);
            write_plan[i] = scoreboard_can_write(m, i);
        }

        /* APPLY: issue before writes so new consumers receive wakeups. */
        if (issue_plan != INVALID_ID) {
            scoreboard_issue(m, issue_plan);
            progress = true;
        }

        for (int i = 0; i < m->total_units; ++i) {
            if (read_plan[i]) {
                scoreboard_read(m, i);
                progress = true;
            }
            if (m->units[i].state == FU_EXECUTING)
                progress = true;
        }

        /* Operand Read counts as the first execution cycle. */
        execute_cycle(m);

        for (int i = 0; i < m->total_units; ++i) {
            if (write_plan[i]) {
                scoreboard_write(m, i);
                progress = true;
            }
        }

        /* Snapshot includes the Write cycle; free units only afterward. */
        if (trace_unit(m, traceunit_out) != 0)
            goto cleanup;
        for (int i = 0; i < m->total_units; ++i)
            if (write_plan[i])
                scoreboard_release(m, i);

        /* A newly fetched instruction cannot issue until the next cycle. */
        int old_pc = m->pc;
        fetch_instruction(m);
        if (m->pc != old_pc)
            progress = true;

        if (m->halt_issued && all_units_free(m))
            break;
        if (!progress) {
            report_stall(m);
            goto cleanup;
        }
        if (m->cycle == INT_MAX) {
            fprintf(stderr, "Cycle counter overflow\n");
            goto cleanup;
        }
        ++m->cycle;
    }
    status = 0;

cleanup:
    free(read_plan);
    free(write_plan);
    return status;
}

int write_outputs(const Machine *m, const char *memout_path,
                  const char *regout_path, const char *traceinst_path)
{
    if (save_memout(memout_path, m->memory) != 0
        || save_regout(regout_path, m->registers) != 0)
        return -1;

    FILE *out = fopen(traceinst_path, "w");
    if (!out)
        return -1;

    int status = 0;
    for (int i = 0; i < m->trace_count; ++i) {
        const InstructionTrace *t = &m->traces[i];
        if (fprintf(out, "%08" PRIX32 " %d %s %d %d %d %d\n",
                    t->instruction, t->pc, m->units[t->unit_id].name,
                    t->issue_cycle, t->read_cycle,
                    t->exec_end_cycle, t->write_cycle) < 0) {
            status = -1;
            break;
        }
    }
    if (fclose(out) != 0)
        status = -1;
    return status;
}
