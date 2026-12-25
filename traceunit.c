#include "scoreboard.h"

static void format_register(char name[16], int reg)
{
    if (reg == INVALID_ID) {
        name[0] = '-';
        name[1] = '\0';
    } else {
        /* Legal indices are 0..15. */
        snprintf(name, 16, "F%d", reg);
    }
}

static const char *producer_name(const Machine *m, int id)
{
    if (id < 0 || id >= m->total_units)
        return "-";
    return m->units[id].name;
}

int trace_unit(const Machine *m, FILE *out)
{
    const FunctionalUnit *u;
    char fi[16], fj[16], fk[16];

    if (out == NULL || m->trace_unit_id < 0
        || m->trace_unit_id >= m->total_units)
        return -1;
    u = &m->units[m->trace_unit_id];

    /* Only busy cycles are recorded, including the planned Write cycle. */
    if (u->state == FU_FREE)
        return 0;

    format_register(fi, u->Fi);
    format_register(fj, u->Fj);
    format_register(fk, u->Fk);

    return fprintf(out, "%d %s %s %s %s %s %s %s %s\n",
                   m->cycle, u->name, fi, fj, fk,
                   producer_name(m, u->Qj), producer_name(m, u->Qk),
                   u->Rj ? "Yes" : "No", u->Rk ? "Yes" : "No") < 0
           ? -1 : 0;
}
