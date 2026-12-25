#include "commands.h"
#include "ctype.h"
#include "limits.h"
#include "stdio.h"
#include "stdlib.h"

typedef struct {
    const char *cursor;
    int error;
} calc_parser_t;

static void calc_skip_space(calc_parser_t *parser) {
    while (*parser->cursor != '\0' &&
           isspace((unsigned char)*parser->cursor)) {
        parser->cursor++;
    }
}

static long calc_expression(calc_parser_t *parser);

static long calc_primary(calc_parser_t *parser) {
    calc_skip_space(parser);
    if (*parser->cursor == '(') {
        parser->cursor++;
        long value = calc_expression(parser);
        calc_skip_space(parser);
        if (*parser->cursor != ')') {
            parser->error = 1;
            return 0;
        }
        parser->cursor++;
        return value;
    }

    char *end = NULL;
    long value = strtol(parser->cursor, &end, 10);
    if (end == parser->cursor) {
        parser->error = 1;
        return 0;
    }
    parser->cursor = end;
    return value;
}

static long calc_unary(calc_parser_t *parser) {
    calc_skip_space(parser);
    if (*parser->cursor == '+') {
        parser->cursor++;
        return calc_unary(parser);
    }
    if (*parser->cursor == '-') {
        parser->cursor++;
        long value = calc_unary(parser);
        if (value == LONG_MIN) {
            parser->error = 1;
            return 0;
        }
        return -value;
    }
    return calc_primary(parser);
}

static long calc_term(calc_parser_t *parser) {
    long value = calc_unary(parser);
    while (!parser->error) {
        calc_skip_space(parser);
        char op = *parser->cursor;
        if (op != '*' && op != '/' && op != '%') {
            break;
        }
        parser->cursor++;
        long rhs = calc_unary(parser);
        if (parser->error) {
            return 0;
        }
        if ((op == '/' || op == '%') && rhs == 0) {
            parser->error = 1;
            return 0;
        }
        if (op == '*') {
            value *= rhs;
        } else if (op == '/') {
            value /= rhs;
        } else {
            value %= rhs;
        }
    }
    return value;
}

static long calc_expression(calc_parser_t *parser) {
    long value = calc_term(parser);
    while (!parser->error) {
        calc_skip_space(parser);
        char op = *parser->cursor;
        if (op != '+' && op != '-') {
            break;
        }
        parser->cursor++;
        long rhs = calc_term(parser);
        if (parser->error) {
            return 0;
        }
        if (op == '+') {
            value += rhs;
        } else {
            value -= rhs;
        }
    }
    return value;
}

void cmd_calc(const char *args) {
    if (!args || *args == '\0') {
        shell_puts("usage: calc <integer expression>\n", 0x0C);
        return;
    }

    calc_parser_t parser;
    parser.cursor = args;
    parser.error = 0;

    long result = calc_expression(&parser);
    calc_skip_space(&parser);
    if (parser.error || *parser.cursor != '\0') {
        shell_puts("calc: invalid expression\n", 0x0C);
        return;
    }

    char output[32];
    (void)snprintf(output, sizeof(output), "%ld\n", result);
    shell_puts(output, 0x07);
}
