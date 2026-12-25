#ifndef SCOREBOARD_CONTROL_H
#define SCOREBOARD_CONTROL_H

#include "common.h"
#include <stdio.h>

/* Partner A: scoreboard control and traceunit.
 * Before initialization, Partner B allocates units and sets their static
 * id, name, type and latency. Initialization resets dynamic FU fields,
 * reg_result entries, and trace_count, without changing memory/registers.
 */
void scoreboard_init(Machine *m);

/* PLAN: read-only checks against the state at cycle start.
 * plan_issue returns a unit ID, INVALID_ID for stall/empty,
 * or ISSUE_HALT if HALT is at the queue head.
 */
int scoreboard_plan_issue(const Machine *m);
bool scoreboard_can_read(const Machine *m, int unit_id);
bool scoreboard_can_write(const Machine *m, int unit_id);

/* APPLY: call only for decisions approved in the planning phase.
 * scoreboard_issue handles an approved unit ID or ISSUE_HALT.
 * scoreboard_read latches operands and starts the execution counter.
 * scoreboard_write calls commit_result, wakes consumers, clears the
 * destination reservation, and records the write cycle.
 * The written unit remains traceable until scoreboard_release.
 */
void scoreboard_issue(Machine *m, int unit_id);
void scoreboard_read(Machine *m, int unit_id);
void scoreboard_write(Machine *m, int unit_id);
void scoreboard_release(Machine *m, int unit_id);

/* After updates but before releasing written units; one row if the
 * configured unit was busy this cycle. Returns 0 on success, -1 on error.
 */
int trace_unit(const Machine *m, FILE *out);

#endif
