#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

typedef struct {
    enum { Greater, Less, None } Kind;
    long long y;
} Condition;
typedef struct {
    enum { Add, Sub } Kind;
    long long x;
    Condition c;
} Instruction;

void print_instruction(Instruction *i) {
    switch (i->Kind) {
    case Add:
        printf("Add(%lld", i->x);
        break;
    case Sub:
        printf("Sub(%lld", i->x);
        break;
    }
    switch (i->c.Kind) {
    case Greater:
        printf(", Grater(%lld))\n", i->c.y);
        break;
    case Less:
        printf(", Less(%lld))\n", i->c.y);
        break;
    case None:
        printf(")\n");
        break;
    }
}

Instruction *parse_instruction(char *line) {
    Instruction *i = malloc(sizeof(Instruction));
    i->c.Kind = None;

    char *ptr = line;
    ptr += 6;

    if (*ptr == 'a') {
        ptr += 6;
        int sign = 1;
        if (*ptr == '-') {
            sign = -1;
            ptr++;
        }
        long long x = atoll(ptr);

        i->Kind = Add;
        i->x = sign * x;

        while (*ptr != ' ' && *ptr != '\n') {
            ptr++;
        }
        if (*ptr == ' ') {
            ptr += 8;
            if (*ptr == '<') {
                ptr += 2;
                i->c.Kind = Less;
                sign = 1;
                if (*ptr == '-') {
                    sign = -1;
                    ptr++;
                }
                long long y = atoll(ptr);
                i->c.y = sign * y;
            } else {
                ptr += 2;
                i->c.Kind = Greater;
                sign = 1;
                if (*ptr == '-') {
                    sign = -1;
                    ptr++;
                }
                long long y = atoll(ptr);
                i->c.y = sign * y;
            }
        }
    } else {
        int sign = 1;
        if (*ptr == '-') {
            sign = -1;
            ptr++;
        }
        long long x = atoll(ptr);
        while (*ptr != ' ') {
            ptr++;
        }
        i->Kind = Sub;
        i->x = sign * x;
        ptr += 6;
        if (*ptr == ' ') {
            ptr += 8;
            if (*ptr == '<') {
                ptr += 2;
                i->c.Kind = Less;
                sign = 1;
                if (*ptr == '-') {
                    sign = -1;
                    ptr++;
                }
                long long y = atoll(ptr);
                i->c.y = sign * y;
            } else {
                ptr += 2;
                i->c.Kind = Greater;
                sign = 1;
                if (*ptr == '-') {
                    sign = -1;
                    ptr++;
                }
                long long y = atoll(ptr);
                i->c.y = sign * y;
            }
        }
    }

    return i;
}

bool check_condition(Condition c, long long x) {
    switch (c.Kind) {
    case Greater:
        return x > c.y;
    case Less:
        return x < c.y;
    case None:
        return true;
    }
}

long long run_instructions(Instruction **instructions, int input) {
    long long acc = input;
    for (int i = 0; i < arrlen(instructions); i++) {
        Instruction *instr = instructions[i];
        // printf("acc=%lld; ", acc);
        // print_instruction(instr);
        if (check_condition(instr->c, acc)) {
            // printf("\tCheck OK\n");
            switch (instr->Kind) {
            case Add:
                acc += instr->x;
                break;
            case Sub:
                acc = instr->x - acc;
                break;
            }
        }
    }
    return acc;
}

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    Instruction **instructions = NULL;

    char *line;
    size_t len;
    size_t read;
    while ((read = getline(&line, &len, file)) != (size_t)-1) {
        if (read <= 1) {
            break;
        }
        arrpush(instructions, parse_instruction(line));
    }

    // for (int i = 0; i < arrlen(instructions); i++) {
    //     print_instruction(instructions[i]);
    // }
    long long location_id = run_instructions(instructions, 2026);
    printf("location_id=%lld\n", location_id);

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    for (int i = 0; i < arrlen(instructions); i++) {
        free(instructions[i]);
    }
    arrfree(instructions);

    fclose(file);
    free(line);
}
