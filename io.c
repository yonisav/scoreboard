#define _CRT_SECURE_NO_WARNINGS
#include "io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <inttypes.h>

/* remove whitespaces, newline, etc */
static char* trim(char* str) {
    while (*str && isspace((unsigned char)*str)) {
        str++;
    }
    if (*str == '\0') {
        return str;
    }

    char* end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        *end = '\0';
        end--;
    }
    return str;
}

int config_load(const char* path, Config* cfg) {
    if (!path || !cfg) {
        return -1;
    }

    FILE* fp = fopen(path, "r");
    if (!fp) {
        fprintf(stderr, "Error: Could not open config file '%s'\n", path);
        return -1;
    }

    memset(cfg, 0, sizeof(*cfg));

    char line[256];
    while (fgets(line, sizeof(line), fp) != NULL) {
        char* eq = strchr(line, '=');
        if (!eq) {
            continue; 
        }

        *eq = '\0';
        char* key = trim(line);
        char* val = trim(eq + 1);

        /* Accept the assignment's spaces and legacy underscore spelling. */
        for (char *p = key; *p; ++p) {
            if (*p == '_')
                *p = ' ';
        }

        static const char *const unit_keys[NUM_FU_TYPES] = {
            "ld nr units", "st nr units", "add nr units",
            "sub nr units", "mul nr units", "div nr units"
        };
        static const char *const delay_keys[NUM_FU_TYPES] = {
            "ld delay", "st delay", "add delay",
            "sub delay", "mul delay", "div delay"
        };
        if (strcmp(key, "trace unit") == 0) {
            if (!*val || strlen(val) >= sizeof(cfg->trace_unit)) {
                fclose(fp);
                return -1;
            }
            strcpy(cfg->trace_unit, val);
            continue;
        }

        for (int i = 0; i < NUM_FU_TYPES; ++i) {
            int *target = NULL;
            if (strcmp(key, unit_keys[i]) == 0)
                target = &cfg->num_units[i];
            else if (strcmp(key, delay_keys[i]) == 0)
                target = &cfg->delay[i];
            if (target) {
                char *end;
                errno = 0;
                long value = strtol(val, &end, 10);
                if (errno || end == val || *end || value < 0 || value > INT_MAX) {
                    fclose(fp);
                    return -1;
                }
                *target = (int)value;
                break;
            }
        }
    }

    if (ferror(fp) || !cfg->trace_unit[0]) {
        fclose(fp);
        return -1;
    }
    for (int i = 0; i < NUM_FU_TYPES; ++i) {
        if (cfg->num_units[i] > 0 && cfg->delay[i] <= 0) {
            fclose(fp);
            return -1;
        }
    }

    fclose(fp);
    return 0;
}

int memory_load(const char* path, uint32_t mem[MEM_SIZE]) {
    if (!path || !mem) {
        return -1;
    }

    /* 0 all the mem for safety */
    memset(mem, 0, sizeof(uint32_t) * MEM_SIZE);

    FILE* fp = fopen(path, "r");
    if (!fp) {
        fprintf(stderr, "Error: Could not open memin file '%s'\n", path);
        return -1;
    }

    char line[64];
    int idx = 0;

    while (idx < MEM_SIZE && fgets(line, sizeof(line), fp) != NULL) {
        char* trimmed = trim(line);
        if (*trimmed == '\0') {
            continue; 
        }

        mem[idx++] = (uint32_t)strtoul(trimmed, NULL, 16);
    }

    fclose(fp);
    return 0;
}

int save_memout(const char* path, const uint32_t mem[MEM_SIZE]) {
    if (!path || !mem) {
        return -1;
    }

    FILE* fp = fopen(path, "w");
    if (!fp) {
        fprintf(stderr, "Error: Could not open memout file '%s'\n", path);
        return -1;
    }

    for (int i = 0; i < MEM_SIZE; i++) {
        fprintf(fp, "%08" PRIX32 "\n", mem[i]);
    }

    fclose(fp);
    return 0;
}

int save_regout(const char* path, const float regs[NUM_REGS]) {
    if (!path || !regs) {
        return -1;
    }

    FILE* fp = fopen(path, "w");
    if (!fp) {
        fprintf(stderr, "Error: Could not open regout file '%s'\n", path);
        return -1;
    }

    for (int i = 0; i < NUM_REGS; i++) {
        fprintf(fp, "%f\n", regs[i]);
    }

    fclose(fp);
    return 0;
}