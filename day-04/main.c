#define _GNU_SOURCE

#ifdef TIME_IT
#include <sys/time.h>
#endif

#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

int produce_instruction_len(int barcode_len, char *barcode) {
    int start = 0;
    while (start < barcode_len && barcode[start] == '?') {
        start++;
    }
    if (start == barcode_len)
        return barcode_len;

    int best = barcode_len;
    for (int i = barcode_len - start; i > 0; i--) {
        int repetitions = barcode_len / i;

        bool ok = true;
        for (int j = 0; j < i && ok; j++) {
            char left = barcode[start + j];

            if (left == '?') {
                continue;
            }

            for (int k = 1; k < repetitions; k++) {
                int right_offset = start + j + i * k;
                if (right_offset >= barcode_len)
                    break;

                char right = barcode[right_offset];
                if (right != '?' && left != right) {
                    ok = false;
                    break;
                }
            }
        }
        if (ok) {
            best = i;
        }
    }
    return best;
}

int main(int argc, char *argv[]) {
    (void)argc;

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
        for (int i = 0; i < (int)read - 1; i++) {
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

    arrfree(barcode);
    fclose(file);
    free(line);
}
