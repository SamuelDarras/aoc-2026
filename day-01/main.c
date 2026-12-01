#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    char *key;
    int value;
} Entry;

int entryCmp(const void *l, const void *r) {
    int l_v = ((Entry *)l)->value;
    int r_v = ((Entry *)r)->value;
    return l_v - r_v;
}

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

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
    for (int i = 0; i < shlen(hm); i++) {
        Entry entry = hm[i];
        printf("%.*s : %d\n", 2, entry.key, entry.value);
    }

    int product = atoi(hm[hm_len - 3].key) * atoi(hm[hm_len - 2].key) *
                  atoi(hm[hm_len - 1].key);
    printf("Product = %d\n", product);

    fclose(file);
    free(line);
}
