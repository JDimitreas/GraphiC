#include "lexer.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

/* ---------- token kind tables ---------- */

static const char *const kind_names[TOK__COUNT] = {
#define X(kind, text) #kind,
    TOKEN_LIST(X)
#undef X
};

static const char *const kind_texts[TOK__COUNT] = {
#define X(kind, text) text,
    TOKEN_LIST(X)
#undef X
};

const char *token_kind_name(TokenKind kind) {
    return (kind >= 0 && kind < TOK__COUNT) ? kind_names[kind] : "TOK_?";
}

const char *token_kind_text(TokenKind kind) {
    return (kind >= 0 && kind < TOK__COUNT) ? kind_texts[kind] : "?";
}

/* ---------- character helpers ---------- */

static bool is_digit(char c)       { return c >= '0' && c <= '9'; }
static bool is_ident_start(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static bool is_ident_char(char c)  { return is_ident_start(c) || is_digit(c); }

static char peek_char(const Lexer *lx)  { return lx->cur[0]; }
static char peek_char2(const Lexer *lx) { return lx->cur[0] ? lx->cur[1] : '\0'; }

static char advance_char(Lexer *lx) {
    char c = *lx->cur;
    if (c == '\0') return c;
    lx->cur++;
    if (c == '\n') {
        lx->line++;
        lx->column = 1;
    } else {
        lx->column++;
    }
    return c;
}

static bool match_char(Lexer *lx, char expected) {
    if (peek_char(lx) != expected) return false;
    advance_char(lx);
    return true;
}

/* ---------- token construction ---------- */

typedef struct {
    const char *start;
    int         line;
    int         column;
} Mark;

static Mark mark_here(const Lexer *lx) {
    Mark m = { lx->cur, lx->line, lx->column };
    return m;
}

static Token make_token(const Lexer *lx, Mark m, TokenKind kind) {
    Token t;
    memset(&t, 0, sizeof t);
    t.kind   = kind;
    t.start  = m.start;
    t.length = (size_t)(lx->cur - m.start);
    t.line   = m.line;
    t.column = m.column;
    return t;
}

static Token error_token(const Lexer *lx, Mark m, const char *message) {
    Token t = make_token(lx, m, TOK_ERROR);
    t.as.error = message;
    return t;
}

/* ---------- whitespace and comments ---------- */

/* Skips spaces, newlines and comments. Returns false (and sets *err)
 * if a block comment is never closed. */
static bool skip_trivia(Lexer *lx, Token *err) {
    for (;;) {
        char c = peek_char(lx);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance_char(lx);
        } else if (c == '/' && peek_char2(lx) == '/') {
            while (peek_char(lx) != '\n' && peek_char(lx) != '\0')
                advance_char(lx);
        } else if (c == '/' && peek_char2(lx) == '*') {
            Mark m = mark_here(lx);
            advance_char(lx);
            advance_char(lx);
            for (;;) {
                if (peek_char(lx) == '\0') {
                    *err = error_token(lx, m, "unterminated block comment");
                    return false;
                }
                if (peek_char(lx) == '*' && peek_char2(lx) == '/') {
                    advance_char(lx);
                    advance_char(lx);
                    break;
                }
                advance_char(lx);
            }
        } else {
            return true;
        }
    }
}

/* ---------- identifiers and keywords ---------- */

static const struct { const char *word; TokenKind kind; } keywords[] = {
    { "int",      TOK_INT      },
    { "float",    TOK_FLOAT    },
    { "void",     TOK_VOID     },
    { "if",       TOK_IF       },
    { "else",     TOK_ELSE     },
    { "while",    TOK_WHILE    },
    { "for",      TOK_FOR      },
    { "return",   TOK_RETURN   },
    { "break",    TOK_BREAK    },
    { "continue", TOK_CONTINUE },
    { "diff",     TOK_DIFF     },
};

static Token lex_identifier(Lexer *lx, Mark m) {
    while (is_ident_char(peek_char(lx)))
        advance_char(lx);

    size_t len = (size_t)(lx->cur - m.start);
    for (size_t i = 0; i < sizeof keywords / sizeof keywords[0]; i++) {
        if (strlen(keywords[i].word) == len && memcmp(keywords[i].word, m.start, len) == 0)
            return make_token(lx, m, keywords[i].kind);
    }
    return make_token(lx, m, TOK_IDENT);
}

/* ---------- numbers ---------- */

/*
 * Accepted forms (decimal only):
 *   int:   123
 *   float: 1.5   1.   .5   1e3   1.5e-3   .5E+2
 * A number directly followed by a letter or '_' (e.g. 12abc) is an error.
 */
static Token lex_number(Lexer *lx, Mark m) {
    bool is_float = false;

    while (is_digit(peek_char(lx)))
        advance_char(lx);

    if (peek_char(lx) == '.') {
        is_float = true;
        advance_char(lx);
        while (is_digit(peek_char(lx)))
            advance_char(lx);
    }

    if (peek_char(lx) == 'e' || peek_char(lx) == 'E') {
        is_float = true;
        advance_char(lx);
        if (peek_char(lx) == '+' || peek_char(lx) == '-')
            advance_char(lx);
        if (!is_digit(peek_char(lx))) {
            while (is_ident_char(peek_char(lx)))
                advance_char(lx);
            return error_token(lx, m, "malformed exponent: expected digits after 'e'");
        }
        while (is_digit(peek_char(lx)))
            advance_char(lx);
    }

    if (is_ident_start(peek_char(lx))) {
        while (is_ident_char(peek_char(lx)))
            advance_char(lx);
        return error_token(lx, m, "invalid suffix on number");
    }

    /* Copy into a NUL-terminated buffer so strtoll/strtod stop exactly
     * at the end of this token. */
    size_t len = (size_t)(lx->cur - m.start);
    char buf[128];
    if (len >= sizeof buf)
        return error_token(lx, m, "number literal too long");
    memcpy(buf, m.start, len);
    buf[len] = '\0';

    errno = 0;
    if (is_float) {
        double v = strtod(buf, NULL);
        if (errno == ERANGE && (v > 1.0 || v < -1.0))
            return error_token(lx, m, "float literal out of range");
        Token t = make_token(lx, m, TOK_FLOAT_LIT);
        t.as.float_value = v;
        return t;
    } else {
        long long v = strtoll(buf, NULL, 10);
        if (errno == ERANGE)
            return error_token(lx, m, "int literal out of range");
        Token t = make_token(lx, m, TOK_INT_LIT);
        t.as.int_value = (int64_t)v;
        return t;
    }
}

/* ---------- main scanner ---------- */

static Token scan_token(Lexer *lx) {
    Token err;
    if (!skip_trivia(lx, &err))
        return err;

    Mark m = mark_here(lx);
    char c = peek_char(lx);

    if (c == '\0')
        return make_token(lx, m, TOK_EOF);

    if (is_ident_start(c)) {
        advance_char(lx);
        return lex_identifier(lx, m);
    }

    if (is_digit(c) || (c == '.' && is_digit(peek_char2(lx))))
        return lex_number(lx, m);

    advance_char(lx);
    switch (c) {
    case '(': return make_token(lx, m, TOK_LPAREN);
    case ')': return make_token(lx, m, TOK_RPAREN);
    case '{': return make_token(lx, m, TOK_LBRACE);
    case '}': return make_token(lx, m, TOK_RBRACE);
    case '[': return make_token(lx, m, TOK_LBRACKET);
    case ']': return make_token(lx, m, TOK_RBRACKET);
    case ';': return make_token(lx, m, TOK_SEMI);
    case ',': return make_token(lx, m, TOK_COMMA);
    case '%': return make_token(lx, m, TOK_PERCENT);

    case '+':
        if (match_char(lx, '+')) return make_token(lx, m, TOK_INC);
        if (match_char(lx, '=')) return make_token(lx, m, TOK_PLUS_ASSIGN);
        return make_token(lx, m, TOK_PLUS);
    case '-':
        if (match_char(lx, '-')) return make_token(lx, m, TOK_DEC);
        if (match_char(lx, '=')) return make_token(lx, m, TOK_MINUS_ASSIGN);
        return make_token(lx, m, TOK_MINUS);
    case '*':
        return make_token(lx, m, match_char(lx, '=') ? TOK_STAR_ASSIGN : TOK_STAR);
    case '/':
        return make_token(lx, m, match_char(lx, '=') ? TOK_SLASH_ASSIGN : TOK_SLASH);
    case '=':
        return make_token(lx, m, match_char(lx, '=') ? TOK_EQ : TOK_ASSIGN);
    case '!':
        return make_token(lx, m, match_char(lx, '=') ? TOK_NE : TOK_NOT);
    case '<':
        return make_token(lx, m, match_char(lx, '=') ? TOK_LE : TOK_LT);
    case '>':
        return make_token(lx, m, match_char(lx, '=') ? TOK_GE : TOK_GT);
    case '&':
        if (match_char(lx, '&')) return make_token(lx, m, TOK_AND);
        return error_token(lx, m, "unexpected '&' (did you mean '&&'?)");
    case '|':
        if (match_char(lx, '|')) return make_token(lx, m, TOK_OR);
        return error_token(lx, m, "unexpected '|' (did you mean '||'?)");
    default:
        return error_token(lx, m, "unexpected character");
    }
}

/* ---------- public API ---------- */

void lexer_init(Lexer *lx, const char *source) {
    lx->source     = source;
    lx->cur        = source;
    lx->line       = 1;
    lx->column     = 1;
    lx->has_peeked = false;
}

Token lexer_next(Lexer *lx) {
    if (lx->has_peeked) {
        lx->has_peeked = false;
        return lx->peeked;
    }
    return scan_token(lx);
}

Token lexer_peek(Lexer *lx) {
    if (!lx->has_peeked) {
        lx->peeked     = scan_token(lx);
        lx->has_peeked = true;
    }
    return lx->peeked;
}
