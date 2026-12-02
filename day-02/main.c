#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

int get_value(char c) {
    switch (c) {
    case 'r':
        return 0;
    case 'o':
        return 1;
    case 'y':
        return 2;
    case 'g':
        return 3;
    case 'b':
        return 4;
    case 'v':
        return 5;
    default:
        return -1;
    }
}

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    char *line;
    size_t len;
    size_t read = getline(&line, &len, file);

    // roygbv
    // ro 1
    // ry 2
    // rg 3
    // rb 4
    // rv 5

    // r o y g b v
    // 0 1 2 3 4 5
    int distance = get_value(line[0]);
    for (int i = 1; i < read - 1; i++) {
        int left = get_value(line[i - 1]);
        int right = get_value(line[i]);
        int delta = right - left;
        if (delta <= 0) {
            delta += 6;
        }
        distance += delta;
    }

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    printf("Distance = %d\n", distance);

    fclose(file);
    free(line);
}
