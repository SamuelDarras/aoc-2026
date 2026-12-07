#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>
#include <string.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

typedef struct {
    int key;
} AdjacencyEntry;

typedef struct {
    int key;
} SetEntry;

typedef struct {
    int key;
    AdjacencyEntry *value;
} GraphNode;

typedef struct {
    int key;
    int value;
} Distance;

static void ensure_node(GraphNode **graph, int id) {
    if (!hmgetp_null(*graph, id))
        hmput(*graph, id, NULL);
}

// Dont look, it's just a FSM using gotos...
void decode_line(char *line, GraphNode **graph) {
    int from;
    AdjacencyEntry *to = NULL;
    char buffer[32];
    int buffer_idx = 0;

state_from_id:
    if (*line >= '0' && *line <= '9') {
        buffer[buffer_idx++] = *line;
        line++;
        goto state_from_id;
    } else if (*line == '-') {
        buffer[buffer_idx] = 0;
        from = atoi(buffer);
        buffer_idx = 0;
        goto state_dash;
    }
    goto error;
state_dash:
    if (*line == '-') {
        line++;
        goto state_to;
    }
    goto error;
state_to:
    if (*line >= '0' && *line <= '9') {
        buffer[buffer_idx++] = *line;
        line++;
        goto state_to;
    } else {
        buffer[buffer_idx] = 0;
        hmputs(to, (AdjacencyEntry){atoi(buffer)});
        buffer_idx = 0;
        if (*line == ',') {
            goto state_comma;
        } else if (*line == '\n') {
            goto state_end;
        }
    }
    goto error;
state_comma:
    if (*line == ',') {
        line++;
        goto state_to;
    }
    goto error;
state_end:
    ensure_node(graph, from);

    for (int i = 0; i < hmlen(to); i++) {
        ensure_node(graph, to[i].key);
    }

    for (int i = 0; i < hmlen(to); i++) {
        int neighbour_id = to[i].key;

        GraphNode *from_entry = hmgetp_null(*graph, from);
        GraphNode *to_entry = hmgetp_null(*graph, neighbour_id);

        hmputs(from_entry->value, (AdjacencyEntry){neighbour_id});
        hmputs(to_entry->value, (AdjacencyEntry){from});
    }

    hmfree(to);
    return;
error:
    printf("Incorrect input!\n");
}

/// Return distance from node `from` to every other
Distance *bfs(GraphNode *graph, int from) {
    int *queue = NULL;
    Distance *distances = NULL;
    SetEntry *seen = NULL;

    arrpush(queue, from);

    hmput(distances, from, 0);
    hmputs(seen, (SetEntry){from});

    int head = 0;
    while (head < arrlen(queue)) {
        int node_id = queue[head++];

        GraphNode *node = hmgetp(graph, node_id);

        if (!node) {
            continue;
        }

        AdjacencyEntry *neighbours = node->value;

        for (int i = 0; i < hmlen(neighbours); i++) {
            int neighbour_id = neighbours[i].key;

            if (hmgeti(seen, neighbour_id) != -1) {
                continue;
            }

            hmputs(seen, (SetEntry){neighbour_id});

            int distance = hmget(distances, node_id) + 1;
            hmput(distances, neighbour_id, distance);

            arrpush(queue, neighbour_id);
        }
    }

    arrfree(queue);
    hmfree(seen);

    return distances;
}

typedef struct {
    int x;
    int y;
} Pos;
typedef struct {
    int key;
    Pos value;
} GridCoordinates;

/// Give the list of intersections between the `centers` with `distances`.
/// `distances` contains the distances from each center to the target.
Pos *intersect(GridCoordinates *centers, int *distances) {
    Pos *result = NULL;

    int count = arrlen(distances);
    int cx = centers[0].value.x;
    int cy = centers[0].value.y;
    int d = distances[0];

    for (int dx = -d; dx <= d; dx++) {
        int dy = d - abs(dx);

        int x = cx + dx;

        int y_1 = cy + dy;
        int y_2 = cy - dy;

        bool valid = true;

        // Top half of the diamond
        for (int i = 1; i < count; i++) {
            int xdist = abs(x - centers[i].value.x);
            int ydist = abs(y_1 - centers[i].value.y);

            if (xdist + ydist != distances[i]) {
                valid = false;
                break;
            }
        }

        if (valid) {
            arrpush(result, ((Pos){x, y_1}));
        }

        // Lower half of the diamond.
        // If `dy == 0`, we're at the left and right corners of the diamond,
        // already checked before.
        if (dy != 0) {
            valid = true;

            for (int i = 1; i < count; i++) {
                int xdist = abs(x - centers[i].value.x);
                int ydist = abs(y_2 - centers[i].value.y);

                if (xdist + ydist != distances[i]) {
                    valid = false;
                    break;
                }
            }

            if (valid) {
                arrpush(result, ((Pos){x, y_2}));
            }
        }
    }

    return result;
}

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    GraphNode *graph = NULL;

    char *line = NULL;
    size_t len = 0;
    size_t read;
    while ((read = getline(&line, &len, file)) != (size_t)-1) {
        if (read > 0) {
            decode_line(line, &graph);
        }
    }
    fclose(file);
    free(line);

    // Register the known centers
    GridCoordinates *centers = NULL;
    hmput(centers, 1, ((Pos){47, 30}));
    hmput(centers, 2, ((Pos){29, 59}));
    hmput(centers, 3, ((Pos){56, 35}));
    Distance **bfs_distances = NULL;
    const int TARGET_ID = 2026;
    // And their distances to the target (`id = 2026`)
    int *distances = NULL;
    for (int i = 0; i < hmlen(centers); i++) {
        Distance *bfs_distance = bfs(graph, centers[i].key);
        arrpush(bfs_distances, bfs_distance);
        arrpush(distances, hmget(bfs_distance, TARGET_ID));
    }

    Pos *candidates = NULL;
    int possible_anchor_id = centers[hmlen(centers) - 1].key + 1;
    while (true) {
        arrfree(candidates);
        candidates = intersect(centers, distances);
        // `candidates` can form a line...
        //    +
        //   / \
        //  /   \
        // +  A  +
        //  \   ø \        Here, A and B form a line (ø),
        //   \ ø   \       we have to find at least another center
        //    +  B  +      to pinpoint the target.
        //     \   /
        //      \ /
        //       +
        if (arrlen(candidates) == 1) {
            break;
        }

        // ... so look for a new anchor
        while (true) {
            // Get the distances to the possible anchor from the known centers
            int *anchor_distances = NULL;
            for (int i = 0; i < hmlen(centers); i++) {
                arrpush(anchor_distances,
                        hmget(bfs_distances[i], possible_anchor_id));
            }
            Pos *anchor_candidates = intersect(centers, anchor_distances);
            arrfree(anchor_distances);
            // Same as the target: there can be multiple candidates.
            // In this case, skip to the next id.
            if (arrlen(anchor_candidates) != 1) {
                possible_anchor_id++;
                arrfree(anchor_candidates);
                arrfree(anchor_distances);
                continue;
            }
            // If there is only one candidate, register it as a new centers,
            hmput(centers, possible_anchor_id, anchor_candidates[0]);
            Distance *bfs_distance = bfs(graph, possible_anchor_id);
            arrfree(anchor_candidates);

            // and register the distances.
            arrpush(bfs_distances, bfs_distance);
            arrpush(distances, hmget(bfs_distance, TARGET_ID));

            break;
        }
    }

    printf("coords = %d,%d\n", candidates[0].x, candidates[0].y);

    // Release the different arrays and hashmaps.
    arrfree(distances);
    hmfree(centers);
    for (int i = 0; i < arrlen(bfs_distances); i++) {
        hmfree(bfs_distances[i]);
    }
    arrfree(bfs_distances);

    for (int i = 0; i < hmlen(graph); i++) {
        hmfree(graph[i].value);
    }
    hmfree(graph);
    arrfree(candidates);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif
}
