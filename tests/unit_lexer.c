/* Unit tests for lexer API behaviour that golden files can't show,
 * mainly peek vs next. */
#include <stdio.h>
#include <string.h>

#include "../src/lexer.h"

static int failures = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                    \
        }                                                                  \
    } while (0)

static void test_peek_does_not_consume(void) {
    Lexer lx;
    lexer_init(&lx, "x = 5;");

    Token a = lexer_peek(&lx);
    Token b = lexer_peek(&lx);
    CHECK(a.kind == TOK_IDENT && b.kind == TOK_IDENT);
    CHECK(a.start == b.start);

    Token c = lexer_next(&lx);          /* next returns the peeked token */
    CHECK(c.kind == TOK_IDENT && c.start == a.start);

    CHECK(lexer_peek(&lx).kind == TOK_ASSIGN);
    CHECK(lexer_next(&lx).kind == TOK_ASSIGN);

    Token n = lexer_next(&lx);
    CHECK(n.kind == TOK_INT_LIT && n.as.int_value == 5);
    CHECK(lexer_next(&lx).kind == TOK_SEMI);
    CHECK(lexer_next(&lx).kind == TOK_EOF);
    CHECK(lexer_next(&lx).kind == TOK_EOF);  /* EOF is sticky */
}

static void test_values_and_positions(void) {
    Lexer lx;
    lexer_init(&lx, "foo\n  1.25e2");

    Token id = lexer_next(&lx);
    CHECK(id.kind == TOK_IDENT && id.length == 3 && memcmp(id.start, "foo", 3) == 0);
    CHECK(id.line == 1 && id.column == 1);

    Token f = lexer_next(&lx);
    CHECK(f.kind == TOK_FLOAT_LIT && f.as.float_value == 125.0);
    CHECK(f.line == 2 && f.column == 3);
}

static void test_error_recovery(void) {
    Lexer lx;
    lexer_init(&lx, "a @ b");
    CHECK(lexer_next(&lx).kind == TOK_IDENT);
    CHECK(lexer_next(&lx).kind == TOK_ERROR);
    CHECK(lexer_next(&lx).kind == TOK_IDENT);   /* keeps going after an error */
    CHECK(lexer_next(&lx).kind == TOK_EOF);
}

int main(void) {
    test_peek_does_not_consume();
    test_values_and_positions();
    test_error_recovery();
    if (failures) {
        fprintf(stderr, "unit_lexer: %d check(s) failed\n", failures);
        return 1;
    }
    printf("unit_lexer: all checks passed\n");
    return 0;
}
