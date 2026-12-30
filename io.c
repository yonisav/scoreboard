#define _CRT_SECURE_NO_WARNINGS
#include "io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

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

int load_config(const char* path, Config* cfg) {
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

        if (strcmp(key, "add_nr_units") == 0)      cfg->add_nr_units = atoi(val);
        else if (strcmp(key, "sub_nr_units") == 0) cfg->sub_nr_units = atoi(val);
        else if (strcmp(key, "mul_nr_units") == 0) cfg->mul_nr_units = atoi(val);
        else if (strcmp(key, "div_nr_units") == 0) cfg->div_nr_units = atoi(val);
        else if (strcmp(key, "ld_nr_units") == 0)  cfg->ld_nr_units = atoi(val);
        else if (strcmp(key, "st_nr_units") == 0)  cfg->st_nr_units = atoi(val);
        else if (strcmp(key, "add_delay") == 0)    cfg->add_delay = atoi(val);
        else if (strcmp(key, "sub_delay") == 0)    cfg->sub_delay = atoi(val);
        else if (strcmp(key, "mul_delay") == 0)    cfg->mul_delay = atoi(val);
        else if (strcmp(key, "div_delay") == 0)    cfg->div_delay = atoi(val);
        else if (strcmp(key, "ld_delay") == 0)     cfg->ld_delay = atoi(val);
        else if (strcmp(key, "st_delay") == 0)     cfg->st_delay = atoi(val);
        else if (strcmp(key, "trace_unit") == 0) {
            strncpy(cfg->trace_unit, val, MAX_UNIT_NAME - 1);
            cfg->trace_unit[MAX_UNIT_NAME - 1] = '\0';
        }
    }

    fclose(fp);
    return 0;
}

int load_memin(const char* path, uint32_t mem[MEM_SIZE]) {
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
        fprintf(fp, "%08X\n", mem[i]);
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