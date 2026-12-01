#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

    char *line;
    size_t len;
    size_t read;
    while ((read = getline(&line, &len, file)) != (size_t)-1) {
    }

    fclose(file);
    free(line);
}
