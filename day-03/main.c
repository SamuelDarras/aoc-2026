#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

typedef struct {
    int x;
    int y;
} Pos;
typedef struct {
    Pos key;
} Entry;

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    Entry *set = NULL;

    char *line;
    size_t len;
    size_t read;

    int width, height;

    int y = 0;
    while ((read = getline(&line, &len, file)) != (size_t)-1) {
        if (y == 0) {
            width = read - 1;
        }
        for (int x = 0; x < read - 1; x++) {
            if (line[x] == '#') {
                Entry e = {.key = {x, y}};
                hmputs(set, e);
            }
        }
        y++;
    }
    height = y;

    int count = 0;
    for (int i = 0; i < hmlen(set); i++) {
        Pos p = set[i].key;
        // printf("Try: {.x = %d, .y = %d}\n", p.x, p.y);
        for (int offset_x = 1; offset_x < width; offset_x++) {
            for (int offset_y = 0; offset_y < height - 1; offset_y++) {
                Pos right = {p.x + offset_x, p.y + offset_y};
                Pos down = {p.x - offset_y, p.y + offset_x};
                Pos down_right = {down.x + offset_x, down.y + offset_y};
                // printf("\t     Right = {.x = %d, .y = %d}\n", right.x, right.y);
                // printf("\t      Down = {.x = %d, .y = %d}\n", down.x, down.y);
                // printf("\tDown Right = {.x = %d, .y = %d}\n", down_right.x,
                //        down_right.y);
                if (hmgeti(set, right) >= 0 && hmgeti(set, down) >= 0 &&
                    hmgeti(set, down_right) >= 0) {
                    count++;
                }
            }
        }
    }

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    printf("Count = %d\n", count);

    fclose(file);
    free(line);
}
