#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

int produce_instruction_len(int barcode_len, char *line) {
    int start = 0;
    int end = 0;
    bool in_span = false;
    for (int i = 0; i < barcode_len; i++) {
        if (!in_span && line[i] == '?') {
            start++;
        } else {
            in_span = true;
        }
        if (in_span && line[i] != '?') {
            end = i;
        }
    }
    if (start >= end) {
        return 1;
    }

    int best = end - start + 1;
    for (int i = end - start + 1; i > 0; i--) {
        bool ok = true;
        for (int j = 0; j < i; j++) {
            int left_check_start = start;
            int left_offset = left_check_start + j;
            char left = line[left_offset];

            bool repeat_ok = true;
            for (int k = 1; k < (barcode_len * 2) / i; k++) {
                int right_check_start = start + i * k;
                int right_offset = right_check_start + j;
                char right = line[right_offset];
                if (left == '?') {
                    left = right;
                }
                if (right_offset >= barcode_len || left == '?' ||
                    right == '?' || left == right) {
                    continue;
                }
                repeat_ok = false;
                break;
            }
            if (!repeat_ok) {
                ok = false;
                break;
            }
        }
        if (ok) {
            best = i;
        }
    }
    return best;
}

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    char *barcode = NULL;

    char *line;
    size_t len;
    size_t read;

    while ((read = getline(&line, &len, file)) != (size_t)-1) {
        for (int i = 0; i < read - 1; i++) {
            arrput(barcode, line[i]);
        }
    }

    int sum = produce_instruction_len(arrlen(barcode), barcode);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    printf("Sum = %d\n", sum);

    fclose(file);
    free(line);
}
