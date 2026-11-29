#define _POSIX_C_SOURCE 200809L
#include "zigma_version.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include "zigma_area_command.h"

/* Upper local protocol captured from this app-server branch. No queue reads. */
int main(int argc, char **argv) {
    if (zigma_version_only(argc, argv, "zigma-area-arm"))
        return 0;
    int dry = argc > 1 && !strcmp(argv[1], "--dry-run"), start = dry ? 2 : 1, count = argc - start;
    if (count < 4 || count % 4 || count / 4 > ZIGMA_AREA_MAX) {
        fprintf(stderr,
                "Usage: zigma-area [--dry-run] X_MIN Y_MIN X_MAX Y_MAX [X_MIN Y_MIN X_MAX Y_MAX "
                "...] (1-%d rectangles)\n",
                ZIGMA_AREA_MAX);
        return 2;
    }
    long p[ZIGMA_AREA_MAX * 4];
    for (int i = 0; i < count; i++) {
        char *end;
        errno = 0;
        p[i] = strtol(argv[start + i], &end, 10);
        if (errno || end == argv[start + i] || *end || p[i] < -20000 || p[i] > 20000)
            return 2;
    }
    return area_commands(p, count / 4, dry);
}
