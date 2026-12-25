#ifndef SCOREBOARD_SIMULATOR_H
#define SCOREBOARD_SIMULATOR_H

#include "common.h"
#include <stdio.h>

/* Partner B: configuration, memory, queue, execution and main loop.
 * File and initialization routines return 0 on success, -1 on failure.
 */
int config_load(const char *path, Config *config);
int memory_load(const char *path, uint32_t memory[MEM_SIZE]);

/* Initializes machine state, allocates units, sets F[i] = (float)i,
 * resolves trace_unit_id, and calls scoreboard_init.
 * Call memory_load afterward to load the program and data.
 */
int machine_init(Machine *m, const Config *config);
void machine_destroy(Machine *m);

Instruction decode_instruction(uint32_t raw, int pc);

/* FIFO interface. Peek returns NULL if empty.
 * Pop/push return false on empty/full respectively.
 */
const Instruction *queue_peek(const Machine *m);
bool queue_pop(Machine *m, Instruction *out);
bool queue_push(Machine *m, Instruction inst);

/* At most one instruction is fetched; stop if full or fetch_stopped.
 * Fetching HALT sets fetch_stopped but still enqueues HALT.
 */
void fetch_instruction(Machine *m);

/* Read-only query for an LD/ST instruction at issue time. */
bool memory_can_issue(const Machine *m, Instruction inst);

/* For each executing unit, advance execution by one cycle, including
 * units whose operands were read this cycle. On completion calculate
 * result, write exec_end_cycle and set FU_WAIT_WRITE.
 */
void execute_cycle(Machine *m);

/* Called by scoreboard_write. Update a register or memory only;
 * do not change scoreboard reservations, traces, or FU state.
 */
void commit_result(Machine *m, int unit_id);

/* Simulate until HALT is issued and all units are free.
 * Writes traceunit incrementally into the supplied open stream.
 */
int run_simulator(Machine *m, FILE *traceunit_out);

/* Called after successful simulation; emit all three output files.
 * traceinst is written using the issue-ordered traces array.
 */
int write_outputs(const Machine *m,
                  const char *memout_path,
                  const char *regout_path,
                  const char *traceinst_path);

#endif
