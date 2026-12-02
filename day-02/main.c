#define _GNU_SOURCE
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

int main(int argc, char *argv[]) {
    if (argc != 2) {
        return 1;
    }
    FILE *file = fopen(argv[1], "r");
    if (!file) {
        return 1;
    }

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    fseek(file, 0, SEEK_END);
    int len = ftell(file);

    int distance = (len - 1) * 6 - 5;

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    printf("Distance = %d\n", distance);

    fclose(file);
}
