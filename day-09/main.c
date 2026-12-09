#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

typedef struct {
    enum { H = 1, V, TL, TR, BL, BR, OBS } Kind;
    enum { Undamaged, Deduced } status;
} Trace;

typedef struct {
    int x;
    int y;
} Pos;

typedef struct {
    Pos key;
    Trace value;
} PosEntry;

typedef enum {
    Top = 0b0001,
    Bottom = 0b0010,
    Left = 0b0100,
    Right = 0b1000,
} PossibleConnection;

void print_trace(Trace t) {
    switch (t.Kind) {
    case H:
        printf("-");
        break;
    case V:
        printf("|");
        break;
    case BL:
        printf("7");
        break;
    case BR:
        printf("F");
        break;
    case TL:
        printf("J");
        break;
    case TR:
        printf("L");
        break;
    case OBS:
        printf("#");
        break;
    }
}

void print_grid(PosEntry *traces, int width, int height, Pos highlight) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            Pos p = (Pos){x, y};
            if (p.x == highlight.x && p.y == highlight.y) {
                printf("\x1b[38;5;76m");
            }
            if (hmgeti(traces, p) == -1) {
                printf(".");
            } else {
                print_trace(hmget(traces, p));
            }
            if (p.x == highlight.x && p.y == highlight.y) {
                printf("\x1b[0m");
            }
        }
        printf("\n");
    }
    printf("\n");
}

static PossibleConnection get_connections(Trace t) {
    switch (t.Kind) {
    case H:
        return Left | Right;
    case V:
        return Top | Bottom;
    case TL:
        return Top | Left;
    case TR:
        return Top | Right;
    case BL:
        return Bottom | Left;
    case BR:
        return Bottom | Right;
    case OBS:
        return 0;
    }
    return 0;
}

PossibleConnection find_possible_connections(PosEntry *traces, Pos pos) {
    PossibleConnection c = Top | Bottom | Left | Right;
    PosEntry *e;

    if ((e = hmgetp_null(traces, ((Pos){pos.x, pos.y - 1}))))
        if (!(get_connections(e->value) & Bottom))
            c &= ~Top;

    if ((e = hmgetp_null(traces, ((Pos){pos.x, pos.y + 1}))))
        if (!(get_connections(e->value) & Top))
            c &= ~Bottom;

    if ((e = hmgetp_null(traces, ((Pos){pos.x - 1, pos.y}))))
        if (!(get_connections(e->value) & Right))
            c &= ~Left;

    if ((e = hmgetp_null(traces, ((Pos){pos.x + 1, pos.y}))))
        if (!(get_connections(e->value) & Left))
            c &= ~Right;

    return c;
}

static void check_neighbor(PosEntry *traces, Pos neighbor,
                           PossibleConnection neighbor_side,
                           PossibleConnection current_side,
                           PossibleConnection *required,
                           PossibleConnection *allowed) {
    PosEntry *e = hmgetp_null(traces, neighbor);
    if (!e)
        return;

    if (get_connections(e->value) & neighbor_side) {
        *required |= current_side;
    } else {
        *allowed &= ~current_side;
    }
}

int find_forced_kind(PosEntry *traces, Pos pos) {
    PossibleConnection required = 0;
    PossibleConnection allowed = Top | Bottom | Left | Right;

    check_neighbor(traces, (Pos){pos.x, pos.y - 1}, Bottom, Top, &required,
                   &allowed);

    check_neighbor(traces, (Pos){pos.x, pos.y + 1}, Top, Bottom, &required,
                   &allowed);

    check_neighbor(traces, (Pos){pos.x - 1, pos.y}, Right, Left, &required,
                   &allowed);

    check_neighbor(traces, (Pos){pos.x + 1, pos.y}, Left, Right, &required,
                   &allowed);

    static const struct {
        PossibleConnection connections;
        int kind;
    } candidates[] = {
        {Top | Bottom, V}, {Left | Right, H},   {Top | Left, TL},
        {Top | Right, TR}, {Bottom | Left, BL}, {Bottom | Right, BR},
    };

    int result = 0;
    int count = 0;

    for (int i = 0; i < 6; i++) {
        PossibleConnection c = candidates[i].connections;

        if ((c & required) != required)
            continue;

        if ((c & ~allowed) != 0)
            continue;

        result = candidates[i].kind;
        count++;
    }

    return count == 1 ? result : 0;
}

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    PosEntry *traces = NULL;

    char *line;
    size_t len;
    size_t read;
    int y = 0;
    int width;
    while ((read = getline(&line, &len, file)) != (size_t)-1) {
        for (int x = 0; x < (int)read - 1; x++) {
            Pos pos = {x, y};
            switch (line[x]) {
            case '#':
                hmput(traces, pos, ((Trace){.Kind = OBS, .status = Undamaged}));
                break;
            case '-':
                hmput(traces, pos, ((Trace){.Kind = H, .status = Undamaged}));
                break;
            case '|':
                hmput(traces, pos, ((Trace){.Kind = V, .status = Undamaged}));
                break;
            case '7':
                hmput(traces, pos, ((Trace){.Kind = BL, .status = Undamaged}));
                break;
            case 'F':
                hmput(traces, pos, ((Trace){.Kind = BR, .status = Undamaged}));
                break;
            case 'J':
                hmput(traces, pos, ((Trace){.Kind = TL, .status = Undamaged}));
                break;
            case 'L':
                hmput(traces, pos, ((Trace){.Kind = TR, .status = Undamaged}));
                break;
            default:
                break;
            }
            width = x + 1;
        }
        y++;
    }
    int height = y;

    for (int i = 0; i < width; i++) {
        hmput(traces, ((Pos){i, -1}), ((Trace){OBS, Undamaged}));
        hmput(traces, ((Pos){i, height}), ((Trace){OBS, Undamaged}));
    }
    for (int i = 0; i < height; i++) {
        hmput(traces, ((Pos){-1, i}), ((Trace){OBS, Undamaged}));
        hmput(traces, ((Pos){width, i}), ((Trace){OBS, Undamaged}));
    }

    // printf("The grid is %dx%d\n", width, height);
    // print_grid(traces, width, height, (Pos){-1, -1});

    bool changed = true;
    while (changed) {
        changed = false;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                Pos p = (Pos){x, y};
                if (hmgeti(traces, p) != -1) {
                    continue;
                }

                Trace new_trace = (Trace){.status = Deduced};
                new_trace.Kind = find_forced_kind(traces, p);

                if (!new_trace.Kind)
                    continue;
                changed = true;
                // printf("Add: ");
                // print_trace(new_trace);
                // printf(" at {%d,%d}\n", x, y);
                hmput(traces, p, new_trace);
                // printf("Changed:\n");
                // print_grid(traces, width, height, p);
            }
        }
    }

    // print_grid(traces, width, height, (Pos){-1, -1});

    long total_cost = 0;
    for (int x = 0; x < width; x++) {
        for (int y = 0; y < height; y++) {
            Pos p = (Pos){x, y};
            int t_idx = hmgeti(traces, p);
            if (t_idx == -1) {
                continue;
            }
            Trace t = traces[t_idx].value;
            int base_cost;
            if (t.Kind == OBS) {
                continue;
            }
            switch (t.Kind) {

            case H:
                base_cost = 3;
                break;
            case V:
                base_cost = 2;
                break;
            case TL:
                base_cost = 13;
                break;
            case TR:
                base_cost = 11;
                break;
            case BL:
                base_cost = 7;
                break;
            case BR:
                base_cost = 5;
                break;
            case OBS:
                assert(false && "Unreachable");
                break;
            }

            int cost = base_cost * (1 + x * 1000 + y);
            total_cost += cost;
        }
    }

    printf("total_cost=%ld\n", total_cost);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    fclose(file);
    free(line);
}
