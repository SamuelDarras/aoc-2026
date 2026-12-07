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
    enum {
        At,
        Offset,
        Between,
    } Kind;
    union {
        struct {
            char *point;
            Pos p;
        } At;
        struct {
            char *p;
            Pos offset;
            char *from;
        } Offset;
        struct {
            char *x;
            char *a;
            char *b;
        } Between;
        struct {
            char *p;
            char *data;
        } raw;
    } as;
} Instruction;

char *eat(char *in, char *match, int match_len) {
    char *ptr = in;
    for (int i = 0; i < match_len && *ptr == match[i]; i++) {
        ptr++;
    }
    return ptr;
}

char *parse_id(char *line, int *o_len) {
    char *start = line;
    while (*line >= 'A' && *line <= 'Z') {
        line++;
    }
    *o_len = line - start;

    char *r = malloc(*o_len + 1);
    memcpy(r, start, *o_len);
    r[*o_len] = 0;
    return r;
}

int parse_number(char *line, int *o_len) {
    int sign = 1;
    if (*line == '-') {
        sign = -1;
        line++;
    } else if (*line == '+') {
        line++;
    }
    char *start = line;
    while (*line >= '0' && *line <= '9') {
        line++;
    }
    *o_len = line - start + 1;
    return atoi(start) * sign;
}

Instruction *decode_line(char *line) {
    Instruction *i = malloc(sizeof(Instruction));
    char *start_id = NULL;
    int count = 0;

    start_id = parse_id(line, &count);
    line += count;

    line = eat(line, " is ", 4);
    if (*line == 'a') {
        line = eat(line, "at ", 3);

        int x = parse_number(line, &count);
        line += count;

        line = eat(line, ",", 1);

        int y = parse_number(line, &count);
        line += count;

        i->Kind = At;
        i->as.At.point = start_id;
        i->as.At.p = (Pos){x, y};
    } else if (*line == 'b') {
        line = eat(line, "between ", 8);

        char *a_id = parse_id(line, &count);
        line += count;

        line = eat(line, " and ", 5);

        char *b_id = parse_id(line, &count);
        line += count;

        i->Kind = Between;
        i->as.Between.x = start_id;
        i->as.Between.a = a_id;
        i->as.Between.b = b_id;
    } else {
        int x = parse_number(line, &count);
        line += count;

        line = eat(line, ",", 1);

        int y = parse_number(line, &count);
        line += count;

        line = eat(line, " from ", 6);

        char *from_id = parse_id(line, &count);
        line += count;

        i->Kind = Offset;
        i->as.Offset.p = start_id;
        i->as.Offset.offset = (Pos){x, y};
        i->as.Offset.from = from_id;
    }
    return i;
}

void print_instruction(Instruction *i) {
    switch (i->Kind) {
    case At:
        printf("At('%s', {%d, %d})\n", i->as.At.point, i->as.At.p.x,
               i->as.At.p.y);
        break;
    case Offset:
        printf("Offset('%s', {%d, %d}, '%s')\n", i->as.Offset.p,
               i->as.Offset.offset.x, i->as.Offset.offset.y, i->as.Offset.from);
        break;
    case Between:
        printf("Between('%s', '%s', '%s')\n", i->as.Between.x, i->as.Between.a,
               i->as.Between.b);
        break;
    }
}

typedef struct {
    char *key;
    Pos value;
} PointPos;

typedef struct {
    char *key;
    Instruction *value;
} InstructionSetEntry;

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    InstructionSetEntry *instructions = NULL;

    char *line;
    size_t len;
    size_t read;
    while ((read = getline(&line, &len, file)) != (size_t)-1) {
        Instruction *i = decode_line(line);
        shput(instructions, i->as.raw.p, i);
    }

    // for (int i = 0; i < shlen(instructions); i++) {
    //     print_instruction(instructions[i].value);
    // }

    Instruction **stack = NULL;

    char **queue = NULL;
    arrpush(queue, "SHOVEL");
    while (arrlen(queue)) {
        char *id = arrpop(queue);
        Instruction *i = shget(instructions, id);
        arrpush(stack, i);
        switch (i->Kind) {
        case At:
            break;
        case Offset:
            arrpush(queue, i->as.Offset.from);
            break;
        case Between:
            arrpush(queue, i->as.Between.a);
            arrpush(queue, i->as.Between.b);
            break;
        }
    }

    // printf("\nSorted usefull:\n");
    // for (int i = 0; i < arrlen(stack); i++) {
    //     print_instruction(stack[i]);
    // }

    PointPos *known = NULL;
    for (int i = arrlen(stack) - 1; i >= 0; i--) {
        Instruction *instr = stack[i];
        switch (instr->Kind) {
        case At:
            shput(known, instr->as.At.point, instr->as.At.p);
            break;
        case Offset: {
            Pos from_pos = shget(known, instr->as.Offset.from);
            Pos offset = instr->as.Offset.offset;
            Pos new_pos = {.x = from_pos.x + offset.x,
                           .y = from_pos.y + offset.y};
            shput(known, instr->as.Offset.p, new_pos);
            break;
        }
        case Between: {
            Pos a_pos = shget(known, instr->as.Between.a);
            Pos b_pos = shget(known, instr->as.Between.b);
            Pos delta = {b_pos.x - a_pos.x, b_pos.y - a_pos.y};
            Pos new_pos = {a_pos.x + delta.x / 2, a_pos.y + delta.y / 2};
            shput(known, instr->as.Between.x, new_pos);
            break;
        }
        }
    }

    Pos shovel_pos = shget(known, "SHOVEL");
    printf("SHOVEL=%d,%d\n", shovel_pos.x, shovel_pos.y);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    fclose(file);
    free(line);
}
