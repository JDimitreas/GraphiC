#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lexer.h"

static char *read_file(const char *path) {
    FILE *f = (strcmp(path, "-") == 0) ? stdin : fopen(path, "rb");
    if (!f) return NULL;

    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) goto fail;

    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += n;
        if (cap - len - 1 == 0) {
            cap *= 2;
            char *grown = realloc(buf, cap);
            if (!grown) goto fail;
            buf = grown;
        }
    }
    if (ferror(f)) goto fail;
    buf[len] = '\0';

    if (f != stdin) fclose(f);
    return buf;

fail:
    free(buf);
    if (f != stdin) fclose(f);
    return NULL;
}

static void print_token(const Token *t) {
    printf("%d:%d %s", t->line, t->column, token_kind_name(t->kind));
    switch (t->kind) {
    case TOK_IDENT:
        printf(" %.*s", (int)t->length, t->start);
        break;
    case TOK_INT_LIT:
        printf(" %lld", (long long)t->as.int_value);
        break;
    case TOK_FLOAT_LIT:
        printf(" %.17g", t->as.float_value);
        break;
    default:
        break;
    }
    putchar('\n');
}

static int dump_tokens(const char *path) {
    char *source = read_file(path);
    if (!source) {
        fprintf(stderr, "graphic: cannot read '%s'\n", path);
        return 2;
    }

    Lexer lx;
    lexer_init(&lx, source);

    int errors = 0;
    for (;;) {
        Token t = lexer_next(&lx);
        if (t.kind == TOK_ERROR) {
            /* Show at most 20 chars of the offending text, stopping at a newline. */
            size_t shown = 0;
            while (shown < t.length && shown < 20 && t.start[shown] != '\n')
                shown++;
            fprintf(stderr, "%s:%d:%d: error: %s near '%.*s'\n",
                    path, t.line, t.column, t.as.error, (int)shown, t.start);
            errors++;
            continue;
        }
        print_token(&t);
        if (t.kind == TOK_EOF) break;
    }

    free(source);
    return errors ? 1 : 0;
}

static void usage(void) {
    fprintf(stderr,
            "usage: graphic --tokens <file.gc>\n"
            "       graphic --tokens -        (read from stdin)\n");
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--tokens") == 0)
        return dump_tokens(argv[2]);

    usage();
    return 2;
}
