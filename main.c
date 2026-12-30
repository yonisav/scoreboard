#define _CRT_SECURE_NO_WARNINGS
#include "simulator.h"

#include <stdlib.h>

int main(int argc, char *argv[])
{
    static Machine m;
    Config config;
    FILE *traceunit_out = NULL;
    int status = EXIT_FAILURE;

    if (argc != 7) {
        fprintf(stderr, "Usage: sim.exe cfg.txt memin.txt memout.txt regout.txt traceinst.txt traceunit.txt\n");
        return EXIT_FAILURE;
    }

    if (config_load(argv[1], &config) != 0) {
        fprintf(stderr, "Cannot load configuration\n");
        return EXIT_FAILURE;
    }
    if (machine_init(&m, &config) != 0) {
        fprintf(stderr, "Cannot initialize machine\n");
        return EXIT_FAILURE;
    }
    if (memory_load(argv[2], m.memory) != 0)
        goto cleanup;

    traceunit_out = fopen(argv[6], "w");
    if (!traceunit_out) {
        fprintf(stderr, "Cannot open traceunit output\n");
        goto cleanup;
    }

    if (run_simulator(&m, traceunit_out) != 0) {
        fprintf(stderr, "Simulation failed\n");
        goto cleanup;
    }
    if (write_outputs(&m, argv[3], argv[4], argv[5]) != 0) {
        fprintf(stderr, "Cannot write simulation outputs\n");
        goto cleanup;
    }
    status = EXIT_SUCCESS;

cleanup:
    if (traceunit_out && fclose(traceunit_out) != 0)
        status = EXIT_FAILURE;
    machine_destroy(&m);
    return status;
}
