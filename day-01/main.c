#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef TIME_IT
#include <sys/time.h>
#endif

typedef struct {
    char *key;
    int value;
} Entry;

int entryCmp(const void *l, const void *r) {
    int l_v = ((Entry *)l)->value;
    int r_v = ((Entry *)r)->value;
    return r_v - l_v;
}

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    Entry *hm = NULL;
    sh_new_arena(hm);
    shdefault(hm, 0);

    char *line;
    size_t len;
    size_t read;
    while ((read = getline(&line, &len, file)) != (size_t)-1) {
        int count = shget(hm, line);
        shput(hm, line, count + 1);
    }

    int hm_len = shlen(hm);
    qsort(hm, hm_len, sizeof(Entry), entryCmp);

    int product = atoi(hm[hm_len - 3].key) * atoi(hm[hm_len - 2].key) *
                  atoi(hm[hm_len - 1].key);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    printf("Product = %d\n", product);

    fclose(file);
    free(line);
}
