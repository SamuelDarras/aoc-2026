#define _GNU_SOURCE
#define STB_DS_IMPLEMENTATION
#include "../stb_ds.h"
#include <stdio.h>

#ifdef TIME_IT
#include <sys/time.h>
#endif

typedef struct {
    enum : char {
        Append,
        Multiply,
        Divide,
        Replace,
        Octal,
        Bksp,
    } Kind;
    union {
        struct {
            char op;
        } Append;
        struct {
            char op;
        } Multiply;
        struct {
            char op;
        } Divide;
        struct {
            char from, to;
        } Replace;
    } as;
} Op;

Op *decode(char *line) {
    Op *ops = NULL;
    char *ptr = line;
    char buffer[16];
    int buffer_idx = 0;

    bool in_op = false;
start:
    switch (*ptr) {
    case '\n':
        return ops;
    case '[':
        in_op = true;
        break;
    case ']':
        buffer[buffer_idx] = '\0';
        in_op = false;
        Op op;
        if (buffer[0] == 'o') {
            op = (Op){.Kind = Octal};
        } else if (buffer[0] == 'b') {
            op = (Op){.Kind = Bksp};
        } else if (buffer_idx > 1 && buffer[1] == '-') {
            op = (Op){.Kind = Replace,
                      .as = {.Replace = {.from = atoi(&buffer[0]),
                                         .to = atoi(&buffer[3])}}};
        } else {
            int operand = atoi(&buffer[1]);
            int kind = -1;
            switch (buffer[0]) {
            case '*':
                kind = Multiply;
                break;
            case '/':
                kind = Divide;
                break;
            default:
                kind = Append;
            }
            op = (Op){.Kind = kind, {{operand}}};
        }
        arrpush(ops, op);

        buffer_idx = 0;
        break;
    default:
        if (in_op && buffer_idx < (int)sizeof(buffer) - 1) {
            buffer[buffer_idx++] = *ptr;
        }
        break;
    }
    ptr++;
    goto start;
}

int exec_Op(Op *op, int on) {
    char buffer[5];
    switch (op->Kind) {
    case Append:
        return on * 10 + op->as.Append.op;
    case Multiply:
        return on * op->as.Multiply.op;
    case Divide:
        return on / op->as.Divide.op;
        break;
    case Replace:
        int written = sprintf(buffer, "%d", on);
        for (int i = 0; i < written; i++) {
            if (buffer[i] == '0' + op->as.Replace.from) {
                buffer[i] = '0' + op->as.Replace.to;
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
    (void)argc;
    FILE *file = fopen(argv[1], "r");

#ifdef TIME_IT
    struct timeval tval_before, tval_after, tval_result;
    gettimeofday(&tval_before, NULL);
#endif

    char *line;
    size_t len;
    getline(&line, &len, file);

    Op *ops = decode(line);

    int *queue = NULL;
    arrpush(queue, 0);
    Entry *seen = NULL;

    int sum = 0;
    while (arrlen(queue)) {
        int x = arrpop(queue);
        for (int i = 0; i < arrlen(ops); i++) {
            int result = exec_Op(&ops[i], x);
            if (result <= 9999 && hmgeti(seen, result) == -1) {
                sum += result;
                hmputs(seen, (Entry){.key = result});
                arrpush(queue, result);
            }
        }
    }

#ifdef TIME_IT
    gettimeofday(&tval_after, NULL);
    timersub(&tval_after, &tval_before, &tval_result);
    printf("Time elapsed: %ld.%06lds\n", (long int)tval_result.tv_sec,
           (long int)tval_result.tv_usec);
#endif

    printf("Sum = %d\n", sum);

    arrfree(ops);
    arrfree(queue);
    hmfree(seen);

    fclose(file);
    free(line);
}
