#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

typedef struct {
    int x, y;
} Pos;

typedef struct {
    enum {
        Path,
        Crystal,
        Shelter,
        Bot,
    } Kind;
} Location;

typedef struct {
    Pos key;
    Location value;
} PosEntry;

void prind_grid(PosEntry *grid, Pos dim) {
    for (int y = 0; y < dim.y; y++) {
        for (int x = 0; x < dim.x; x++) {
            PosEntry *e = hmgetp_null(grid, ((Pos){x, y}));
            if (!e) {
                printf("?");
                continue;
            }
            char c;
            switch (e->value.Kind) {
            case Path:
                c = '.';
                break;
            case Crystal:
                c = '#';
                break;
            case Shelter:
                c = 'S';
                break;
            case Bot:
                c = '@';
                break;
            }
            printf("%c", c);
        }
        printf("\n");
    }
}

Pos *find_path(PosEntry *grid, Pos from, Pos to) {
    typedef struct {
        Pos key;
        Pos value;
    } DfsData;

    Pos *stack = NULL;
    DfsData *visited = NULL;

    arrpush(stack, from);
    hmput(visited, from, from);

    const Pos directions[] = {
        {0, -1},
        {0, 1},
        {-1, 0},
        {1, 0},
    };

    int found = 0;

    while (arrlen(stack) > 0) {
        Pos current = arrpop(stack);

        if (current.x == to.x && current.y == to.y) {
            found = 1;
            break;
        }

        for (int i = 0; i < 4; i++) {
            Pos next = {current.x + directions[i].x,
                        current.y + directions[i].y};

            if (hmgeti(visited, next) >= 0)
                continue;

            PosEntry *entry = hmgetp_null(grid, next);
            if (!entry)
                continue;

            if (entry->value.Kind == Crystal)
                continue;

            hmput(visited, next, current);
            arrpush(stack, next);
        }
    }

    Pos *path = NULL;

    if (found) {
        Pos current = to;

        while (current.x != from.x || current.y != from.y) {
            arrpush(path, current);

            DfsData *entry = hmgetp_null(visited, current);
            current = entry->value;
        }

        arrpush(path, from);

        for (int i = 0; i < arrlen(path) / 2; i++) {
            Pos tmp = path[i];
            path[i] = path[arrlen(path) - 1 - i];
            path[arrlen(path) - 1 - i] = tmp;
        }
    }

    arrfree(stack);
    hmfree(visited);

    return path;
}

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    char *line = NULL;
    size_t len;
    size_t read;

    int y = 0;
    int width = 0;
    PosEntry **grids = NULL;
    Pos *dimensions = NULL;
    PosEntry *grid = NULL;
    hminit(grid);
    while ((read = getline(&line, &len, file)) != (size_t)-1) {
        if (*line == '\n') {
            arrpush(grids, grid);
            arrpush(dimensions, ((Pos){width + 1, y}));
            grid = NULL;
            y = 0;
            continue;
        }
        for (int i = 0; i < read - 1; i++) {
            Location l;
            switch (line[i]) {
            case '#':
                l.Kind = Crystal;
                break;
            case '.':
                l.Kind = Path;
                break;
            case 'S':
                l.Kind = Shelter;
                break;
            case '@':
                l.Kind = Bot;
                break;
            }
            hmput(grid, ((Pos){i, y}), l);
            width = i;
        }
        y++;
    }

    fclose(file);
    free(line);

    long long product = 1;
    for (int i = 0; i < arrlen(grids); i++) {
        // printf("Grid n%d of dim (%d,%d) has %d elements\n", i,
        // dimensions[i].x,
        //        dimensions[i].y, hmlen(grids[i]));
        // prind_grid(grids[i], dimensions[i]);
        Pos *robots = NULL;
        Pos *shelters = NULL;
        for (int j = 0; j < hmlen(grids[i]); j++) {
            if (grids[i][j].value.Kind == Bot) {
                arrpush(robots, grids[i][j].key);
            }
            if (grids[i][j].value.Kind == Shelter) {
                arrpush(shelters, grids[i][j].key);
            }
        }

        int grid_sum = 0;
        for (int j = 0; j < arrlen(robots); j++) {
            int min_dist = 0xffff;
            for (int k = 0; k < arrlen(shelters); k++) {
                Pos *path = find_path(grids[i], robots[j], shelters[k]);
                if (path && arrlen(path) - 1 < min_dist) {
                    min_dist = arrlen(path) - 1;
                }
                arrfree(path);
            }
            // printf("min_dist=%d\n", min_dist);
            grid_sum += min_dist;
        }
        arrfree(robots);
        arrfree(shelters);
        // printf("grid_sum=%d\n", grid_sum);
        product *= grid_sum;
    }

    for (int i = 0; i < arrlen(grids); i++) {
        hmfree(grids[i]);
    }
    arrfree(grids);
    arrfree(dimensions);

    printf("product=%lld\n", product);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif
}
