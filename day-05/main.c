#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

typedef struct {
    enum {
        Append,
        Multiply,
        Divide,
        Replace,
        Octal,
        Bksp,
    } Kind;
    int operand1;
    int operand2;
} Op;

Op *decode(char *line, int *o_op_count) {
    Op *ops = malloc(32 * sizeof(Op));
    int ops_idx = 0;
    char *ptr = line - 1;
    char buffer[16];
    int buffer_idx = 0;

    bool in_op = false;
start:
    ptr++;
    switch (*ptr) {
    case '\n':
        return ops;
    case '[':
        in_op = true;
        goto start;
    case ']':
        in_op = false;
        (*o_op_count)++;
        if (buffer[0] == 'o') {
            ops[ops_idx++] = (Op){.Kind = Octal};
        } else if (buffer[0] == 'b') {
            ops[ops_idx++] = (Op){.Kind = Bksp};
        } else if (buffer_idx > 1 && buffer[1] == '-') {
            ops[ops_idx++] = (Op){.Kind = Replace,
                                  .operand1 = atoi(&buffer[0]),
                                  .operand2 = atoi(&buffer[3])};
        } else if (buffer[0] == '*') {
            ops[ops_idx++] =
                (Op){.Kind = Multiply, .operand1 = atoi(&buffer[1])};
        } else if (buffer[0] == '/') {
            ops[ops_idx++] = (Op){.Kind = Divide, .operand1 = atoi(&buffer[1])};
        } else {
            ops[ops_idx++] = (Op){.Kind = Append, .operand1 = atoi(buffer)};
        }

        buffer_idx = 0;
        goto start;
    default: {
        if (in_op) {
            buffer[buffer_idx++] = *ptr;
        }
        goto start;
    }
    }
    return NULL;
}

void print_Op(Op *op) {
    switch (op->Kind) {
    case Append:
        printf("Append (%d)", op->operand1);
        break;
    case Multiply:
        printf("Multiply (%d)", op->operand1);
        break;
    case Divide:
        printf("Divide (%d)", op->operand1);
        break;
    case Replace:
        printf("Replace (%d, %d)", op->operand1, op->operand2);
        break;
    case Octal:
        printf("Octal");
        break;
    case Bksp:
        printf("Bksp");
        break;
    }
}

int exec_Op(Op *op, int on) {
    char buffer[32];
    switch (op->Kind) {
    case Append:
        return on * 10 + op->operand1;
    case Multiply:
        return on * op->operand1;
    case Divide:
        return on / op->operand1;
        break;
    case Replace:
        int written = sprintf(buffer, "%d", on);
        for (int i = 0; i < written; i++) {
            if (buffer[i] == '0' + op->operand1) {
                buffer[i] = '0' + op->operand2;
            }
        }
        return atoi(buffer);
    case Octal:
        sprintf(buffer, "%o", on);
        return atoi(buffer);
    case Bksp:
        return on / 10;
        break;
    }
}

typedef struct {
    int key;
} Entry;

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    char *line;
    size_t len;
    size_t read = getline(&line, &len, file);
    (void)read;

    Entry *set = NULL;

    int op_count;
    Op *ops = decode(line, &op_count);
    for (int i = -1; i < op_count; i++) {
        for (int j = -1; j < op_count; j++) {
            for (int k = -1; k < op_count; k++) {
                int result = 0;
                if (i >= 0) {
                    result = exec_Op(&ops[i], result);
                }
                if (j >= 0) {
                    result = exec_Op(&ops[j], result);
                }
                if (k >= 0) {
                    result = exec_Op(&ops[k], result);
                }
                hmputs(set, (Entry){.key = result});
            }
        }
    }

    int sum = 0;
    for (int i = 0; i < hmlen(set); i++) {
        Entry e = set[i];
        sum += e.key;
    }

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    printf("Sum = %d\n", sum);

    hmfree(set);
    free(ops);
    fclose(file);
    free(line);
}
