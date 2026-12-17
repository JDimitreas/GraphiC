#ifndef GRAPHIC_TOKEN_H
#define GRAPHIC_TOKEN_H

#include <stddef.h>
#include <stdint.h>

/*
 * X-macro list of every token kind: name, printable spelling.
 * Keeping it in one place means the enum and the name table never drift.
 */
#define TOKEN_LIST(X)                \
    /* special */                    \
    X(TOK_EOF,        "<eof>")       \
    X(TOK_ERROR,      "<error>")     \
    /* literals and names */         \
    X(TOK_IDENT,      "identifier")  \
    X(TOK_INT_LIT,    "int literal") \
    X(TOK_FLOAT_LIT,  "float literal") \
    /* keywords */                   \
    X(TOK_INT,        "int")         \
    X(TOK_FLOAT,      "float")       \
    X(TOK_VOID,       "void")        \
    X(TOK_IF,         "if")          \
    X(TOK_ELSE,       "else")        \
    X(TOK_WHILE,      "while")       \
    X(TOK_FOR,        "for")         \
    X(TOK_RETURN,     "return")      \
    X(TOK_BREAK,      "break")       \
    X(TOK_CONTINUE,   "continue")    \
    X(TOK_DIFF,       "diff")        \
    /* operators */                  \
    X(TOK_PLUS,       "+")           \
    X(TOK_MINUS,      "-")           \
    X(TOK_STAR,       "*")           \
    X(TOK_SLASH,      "/")           \
    X(TOK_PERCENT,    "%")           \
    X(TOK_ASSIGN,     "=")           \
    X(TOK_PLUS_ASSIGN,  "+=")        \
    X(TOK_MINUS_ASSIGN, "-=")        \
    X(TOK_STAR_ASSIGN,  "*=")        \
    X(TOK_SLASH_ASSIGN, "/=")        \
    X(TOK_EQ,         "==")          \
    X(TOK_NE,         "!=")          \
    X(TOK_LT,         "<")           \
    X(TOK_GT,         ">")           \
    X(TOK_LE,         "<=")          \
    X(TOK_GE,         ">=")          \
    X(TOK_AND,        "&&")          \
    X(TOK_OR,         "||")          \
    X(TOK_NOT,        "!")           \
    X(TOK_INC,        "++")          \
    X(TOK_DEC,        "--")          \
    /* punctuation */                \
    X(TOK_LPAREN,     "(")           \
    X(TOK_RPAREN,     ")")           \
    X(TOK_LBRACE,     "{")           \
    X(TOK_RBRACE,     "}")           \
    X(TOK_LBRACKET,   "[")           \
    X(TOK_RBRACKET,   "]")           \
    X(TOK_SEMI,       ";")           \
    X(TOK_COMMA,      ",")

typedef enum {
#define X(kind, text) kind,
    TOKEN_LIST(X)
#undef X
    TOK__COUNT
} TokenKind;

typedef struct {
    TokenKind   kind;
    const char *start;   /* points into the source buffer (not NUL-terminated) */
    size_t      length;
    int         line;    /* 1-based */
    int         column;  /* 1-based, counted in bytes */
    union {
        int64_t     int_value;    /* TOK_INT_LIT */
        double      float_value;  /* TOK_FLOAT_LIT */
        const char *error;        /* TOK_ERROR: static message */
    } as;
} Token;

/* Short name of a token kind, e.g. "TOK_PLUS". */
const char *token_kind_name(TokenKind kind);

/* Printable spelling of a token kind, e.g. "+" or "identifier". */
const char *token_kind_text(TokenKind kind);

#endif
