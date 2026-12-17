#ifndef GRAPHIC_LEXER_H
#define GRAPHIC_LEXER_H

#include <stdbool.h>
#include "token.h"

typedef struct {
    const char *source;   /* whole file, NUL-terminated */
    const char *cur;      /* next character to read */
    int         line;
    int         column;
    bool        has_peeked;
    Token       peeked;
} Lexer;

void  lexer_init(Lexer *lx, const char *source);

/* Consume and return the next token. */
Token lexer_next(Lexer *lx);

/* Return the next token without consuming it.
 * Calling peek twice returns the same token; next() then returns it too. */
Token lexer_peek(Lexer *lx);

#endif
