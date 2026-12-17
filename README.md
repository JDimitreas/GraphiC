# GraphiC

A compiler, written in C, for a small typed C-like language aimed at generative graphics.

## Status

The **lexer** is done:

- keywords: `int float void if else while for return break continue diff`
- identifiers, int literals, float literals (`1.5`, `1.`, `.5`, `1e3`, `1.5e-3`)
- operators: `+ - * / %`, `= += -= *= /=`, `== != < > <= >=`, `&& || !`, `++ --`
- punctuation: `( ) { } [ ] ; ,`
- `//` and `/* */` comments
- every token records its line and column
- errors (unknown characters, bad exponents, `12abc`, out-of-range ints, unclosed comments) are reported with their position, and lexing continues afterwards
- `lexer_peek` looks at the next token without consuming it; `lexer_next` consumes it

## Build and test

```sh
make          # builds build/graphic
make test     # unit tests + golden-file tests
```

Dump the tokens of a file:

```sh
./build/graphic --tokens tests/lexer/basics.gc
```

## Layout

```
src/token.h          token kinds (one X-macro list)
src/lexer.h/.c       handwritten lexer
src/main.c           command-line driver (--tokens)
tests/lexer/*.gc     test inputs
tests/lexer/*.out    expected token output
tests/lexer/*.err    expected error output
tests/unit_lexer.c   API tests (peek vs next, values, error recovery)
tests/run_tests.sh   golden-file test runner
```
