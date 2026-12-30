#ifndef IO_H
#define IO_H

/* Config, memory sizes, config_load and memory_load are shared. */
#include "simulator.h"

/* Save the final memory image and floating-point registers. */
int save_memout(const char *path, const uint32_t mem[MEM_SIZE]);
int save_regout(const char *path, const float regs[NUM_REGS]);

#endif
