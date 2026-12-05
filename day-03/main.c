#define _GNU_SOURCE

#define SD_PROC_IMPL
#include "../sd_proc.h"

#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>
#include <stdlib.h>

#include <sys/wait.h>
#include <unistd.h>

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

typedef struct {
    Entry *set;
    int width, height;
} WorkData;

void work(SdContext ctx) {
    WorkData *wd = ctx.user_data;
    int proc_id = ctx.proc_id;
    int proc_count = ctx.proc_count;
    Entry *set = wd->set;
    int width = wd->width;
    int height = wd->height;

    int count = 0;
    int slice_size = hmlen(set) / proc_count;
    int lower = proc_id * slice_size;
    int upper = (proc_id + 1) * slice_size;
    if (proc_id == proc_count - 1) {
        upper = hmlen(set);
    }
    for (int i = lower; i < upper; i++) {
        Pos p = set[i].key;
        for (int offset_x = 1; offset_x < width - p.x; offset_x++) {
            for (int offset_y = 0; offset_y < height - 1 - p.y; offset_y++) {
                Pos right = {p.x + offset_x, p.y + offset_y};
                Pos down = {p.x - offset_y, p.y + offset_x};
                Pos down_right = {down.x + offset_x, down.y + offset_y};
                count += hmgeti(set, right) >= 0 && hmgeti(set, down) >= 0 &&
                         hmgeti(set, down_right) >= 0;
            }
        }
    }
    write(ctx.fd, &count, sizeof(int));
}

int main(int argc, char *argv[]) {
    _(argc);
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    Entry *set = NULL;

    char *line;
    size_t len;
    size_t read_bytes;

    int width, height;

    int y = 0;
    while ((read_bytes = getline(&line, &len, file)) != (size_t)-1) {
        if (y == 0) {
            width = read_bytes - 1;
        }
        for (int x = 0; x < (int)read_bytes - 1; x++) {
            if (line[x] == '#') {
                Entry e = {.key = {x, y}};
                hmputs(set, e);
            }
        }
        y++;
    }
    height = y;

    int n_proc = 10;
    WorkData wd = {.width = width, .height = height, .set = set};
    int sum;
    sd_proc_launch(work, n_proc, (void *)&wd, sd_join_sum, &sum);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    printf("Count = %d\n", sum);

    fclose(file);
    free(line);
}
