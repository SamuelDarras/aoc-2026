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

static void ensure_node(GraphNode **graph, int id) {
    if (!hmgetp_null(*graph, id))
        hmput(*graph, id, NULL);
}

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
    } else {
        goto error;
    }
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
}

typedef struct {
    int key;
    int value;
} Distance;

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

        // if (node_id == to) {
        //     break;
        // }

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
        if (len > 0) {
            decode_line(line, &graph);
        }
    }
    fclose(file);
    free(line);

    int *corners = NULL;
    for (int i = 0; i < hmlen(graph); i++) {
        if (hmlen(graph[i].value) == 2) {
            arrpush(corners, graph[i].key);
            if (arrlen(corners) >= 4) {
                break;
            }
        }
    }

    Distance *distances[4];
    distances[0] = bfs(graph, corners[0]);
    distances[1] = bfs(graph, corners[1]);
    distances[2] = bfs(graph, corners[2]);
    distances[3] = bfs(graph, corners[3]);
    Distance *equidistant = NULL;

    // Keep every nodes at equal distance from two corners
    for (int i = 0; i < hmlen(distances[0]); i++) {
        Distance d = distances[0][i];

        int j = hmgeti(distances[1], d.key);

        if (j != -1 && distances[1][j].value == d.value) {
            hmputs(equidistant, d);
        }
    }
    // Then, discard every nodes that are not at the same distance from another
    // corner
    for (int i = 0; i < hmlen(equidistant);) {
        Distance candidate = equidistant[i];

        int j = hmgeti(distances[2], candidate.key);

        if (j == -1 || distances[2][j].value != candidate.value) {
            hmdel(equidistant, candidate.key);
        } else {
            i++;
        }
    }

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    for (int i = 0; i < hmlen(equidistant); i++) {
        printf("%d@%d\n", equidistant[i].key, equidistant[i].value);
    }
}
