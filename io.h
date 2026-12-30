#ifndef IO_H
#define IO_H

#include <stdint.h>

#define MEM_SIZE 4096
#define NUM_REGS 16
#define MAX_UNIT_NAME 16

typedef struct {
    int add_nr_units;
    int sub_nr_units;
    int mul_nr_units;
    int div_nr_units;
    int ld_nr_units;
    int st_nr_units;

    int add_delay;
    int sub_delay;
    int mul_delay;
    int div_delay;
    int ld_delay;
    int st_delay;

    char trace_unit[MAX_UNIT_NAME];
} Config;

/* load config from cfg.txt. returns 0 on success, -1 on failure. */
int load_config(const char* path, Config* cfg);

/* load memory image from memin.txt into mem array. zero out the rest of the memory. returns 0 on success, -1 on failure. */
int load_memin(const char* path, uint32_t mem[MEM_SIZE]);

/* save the final memory image to memout.txt (4096 lines in 8-digit hexadecimal format). */
int save_memout(const char* path, const uint32_t mem[MEM_SIZE]);

/* save the values of floating-point registers F0-F15 to regout.txt in decimal format. */
int save_regout(const char* path, const float regs[NUM_REGS]);

#endif /* IO_H */