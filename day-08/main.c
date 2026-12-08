#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

void step(char **buffer, int n) {
    for (int i = 0; i < n; i++) {
        arrpush(*buffer, (*buffer)[2 * (n - 1) - i]);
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
    getline(&line, &len, file);

    char *buffer = NULL;
    char *ptr = strchr(line, ':');
    ptr += 2;
    while (*ptr != '\n') {
        arrpush(buffer, *(ptr++));
    }
    free(line);

    getline(&line, &len, file);
    ptr = strchr(line, ':');
    int passwd_start = atoi(ptr + 1);
    free(line);

    getline(&line, &len, file);
    ptr = strchr(line, ':');
    int passwd_len = atoi(ptr + 1);
    free(line);
    fclose(file);

    int step_count = 1;
    while (arrlen(buffer) < passwd_start + passwd_len) {
        // printf("'%.*s'\n", (int)arrlen(buffer), buffer);
        step(&buffer, step_count++);
    }

    printf("pass_password_word=%.*s\n", passwd_len, buffer + passwd_start - 1);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif
}
