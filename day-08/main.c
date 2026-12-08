#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

long long comming_from(long long x, long long seed_len) {
    long long step = 1;
    long long acc = seed_len;

    while (acc + step <= x) {
        acc += step;
        step++;
    }
    long long spot = x - acc;
    return 2 * step - 2 - spot;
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

    char *seed = NULL;
    char *ptr = strchr(line, ':');
    ptr += 2;
    while (*ptr != '\n') {
        arrpush(seed, *(ptr++));
    }
    free(line);
    int seed_len = arrlen(seed);

    getline(&line, &len, file);
    ptr = strchr(line, ':');
    long long passwd_start = atoi(ptr + 1);
    free(line);

    getline(&line, &len, file);
    ptr = strchr(line, ':');
    int passwd_len = atoi(ptr + 1);
    free(line);
    fclose(file);

    passwd_start += 100000000000000;
    char *pass_password_word = malloc(passwd_len);
    for (int i = 0; i < passwd_len; i++) {
        long long temp = passwd_start + i - 1;
        while (temp >= seed_len) {
            temp = comming_from(temp, seed_len);
        }
        pass_password_word[i] = seed[temp];
    }
    arrfree(seed);

    printf("pass_password_word=%.*s\n", passwd_len, pass_password_word);
    free(pass_password_word);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif
}
