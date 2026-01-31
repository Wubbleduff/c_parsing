
#pragma once

#include "common.h"

#define ADD_TOKENS(ADD_TOKEN) \
    ADD_TOKEN(UNKNOWN, "UNKNOWN"), \
    ADD_TOKEN(END, "END"), \
    ADD_TOKEN(IDENTIFIER, "IDENTIFIER"), \
    ADD_TOKEN(CONSTANT, "CONSTANT"), \
    ADD_TOKEN(STRING_LITERAL, "STRING_LITERAL"), \
 \
    ADD_TOKEN(AUTO, "auto"), \
    ADD_TOKEN(BREAK, "break"), \
    ADD_TOKEN(CASE, "case"), \
    ADD_TOKEN(CHAR, "char"), \
    ADD_TOKEN(CONST, "const"), \
    ADD_TOKEN(CONTINUE, "continue"), \
    ADD_TOKEN(DEFAULT, "default"), \
    ADD_TOKEN(DO, "do"), \
    ADD_TOKEN(DOUBLE, "double"), \
    ADD_TOKEN(ELSE, "else"), \
    ADD_TOKEN(ENUM, "enum"), \
    ADD_TOKEN(EXTERN, "extern"), \
    ADD_TOKEN(FLOAT, "float"), \
    ADD_TOKEN(FOR, "for"), \
    ADD_TOKEN(GOTO, "goto"), \
    ADD_TOKEN(IF, "if"), \
    ADD_TOKEN(INLINE, "inline"), \
    ADD_TOKEN(INT, "int"), \
    ADD_TOKEN(LONG, "long"), \
    ADD_TOKEN(REGISTER, "register"), \
    ADD_TOKEN(RESTRICT, "restrict"), \
    ADD_TOKEN(RETURN, "return"), \
    ADD_TOKEN(SHORT, "short"), \
    ADD_TOKEN(SIGNED, "signed"), \
    ADD_TOKEN(SIZEOF, "sizeof"), \
    ADD_TOKEN(STATIC, "static"), \
    ADD_TOKEN(STRUCT, "struct"), \
    ADD_TOKEN(SWITCH, "switch"), \
    ADD_TOKEN(TYPEDEF, "typedef"), \
    ADD_TOKEN(UNION, "union"), \
    ADD_TOKEN(UNSIGNED, "unsigned"), \
    ADD_TOKEN(VOID, "void"), \
    ADD_TOKEN(VOLATILE, "volatile"), \
    ADD_TOKEN(WHILE, "while"), \
    ADD_TOKEN(ALIGNAS, "alignas"), \
    ADD_TOKEN(ALIGNOF, "alignof"), \
    ADD_TOKEN(ATOMIC, "atomic"), \
    ADD_TOKEN(BOOL, "bool"), \
    ADD_TOKEN(COMPLEX, "complex"), \
    ADD_TOKEN(GENERIC, "generic"), \
    ADD_TOKEN(IMAGINARY, "imaginary"), \
    ADD_TOKEN(NORETURN, "noreturn"), \
    ADD_TOKEN(STATIC_ASSERT, "static_assert"), \
    ADD_TOKEN(THREAD_LOCAL, "thread_local"), \
 \
    ADD_TOKEN(ELLIPSIS, "..."), \
    ADD_TOKEN(LSHIFT_ASSIGN, "<<="), \
    ADD_TOKEN(RSHIFT_ASSIGN, ">>="), \
    ADD_TOKEN(ARROW, "->"), \
    ADD_TOKEN(INCREMENT, "++"), \
    ADD_TOKEN(DECREMENT, "--"), \
    ADD_TOKEN(LSHIFT, "<<"), \
    ADD_TOKEN(RSHIFT, ">>"), \
    ADD_TOKEN(LTE, "<="), \
    ADD_TOKEN(GTE, ">="), \
    ADD_TOKEN(EQ, "=="), \
    ADD_TOKEN(NEQ, "!="), \
    ADD_TOKEN(LOGICAL_AND, "&&"), \
    ADD_TOKEN(LOGICAL_OR, "||"), \
    ADD_TOKEN(MULT_ASSIGN, "*="), \
    ADD_TOKEN(DIV_ASSIGN, "/="), \
    ADD_TOKEN(MOD_ASSIGN, "%%="), \
    ADD_TOKEN(ADD_ASSIGN, "+="), \
    ADD_TOKEN(SUB_ASSIGN, "-="), \
    ADD_TOKEN(BITWISE_AND_ASSIGN, "&="), \
    ADD_TOKEN(BITWISE_XOR_ASSIGN, "^="), \
    ADD_TOKEN(BITWISE_OR_ASSIGN, "|="), \
    ADD_TOKEN(LBRACKET, "["), \
    ADD_TOKEN(RBRACKET, "]"), \
    ADD_TOKEN(LPAREN, "("), \
    ADD_TOKEN(RPAREN, ")"), \
    ADD_TOKEN(LBRACE, "{"), \
    ADD_TOKEN(RBRACE, "}"), \
    ADD_TOKEN(DOT, "."), \
    ADD_TOKEN(BITWISE_AND, "&"), \
    ADD_TOKEN(ASTERISK, "*"), \
    ADD_TOKEN(PLUS, "+"), \
    ADD_TOKEN(MINUS, "-"), \
    ADD_TOKEN(BITWISE_NOT, "~"), \
    ADD_TOKEN(LOGICAL_NOT, "!"), \
    ADD_TOKEN(DIV, "/"), \
    ADD_TOKEN(MOD, "%%"), \
    ADD_TOKEN(LT, "<"), \
    ADD_TOKEN(GT, ">"), \
    ADD_TOKEN(BITWISE_XOR, "^"), \
    ADD_TOKEN(BITWISE_OR, "|"), \
    ADD_TOKEN(QUESTION_MARK, "?"), \
    ADD_TOKEN(COLON, ":"), \
    ADD_TOKEN(SEMICOLON, ";"), \
    ADD_TOKEN(ASSIGN, "="), \
    ADD_TOKEN(COMMA, ","), \
    ADD_TOKEN(PREPROCESSOR_DIRECTIVE, "#"), \
    ADD_TOKEN(PREPROCESSOR_CONCAT, "##"),

typedef enum
{
#define AS_ENUM(A, B) TOKEN_##A
    ADD_TOKENS(AS_ENUM)
#undef AS_ENUM

    NUM_TOKEN_TYPES,
} TokenType;

struct Cursor
{
    char* cur;
    const char* start;
    const char* end;
};

struct TokenStr
{
    struct Cursor start;
    struct Cursor end;
};

#define MAX_TOKENS (1024*1024)
struct TokenList
{
    u64 num_tokens;
    struct TokenStr token_strs[MAX_TOKENS];
    TokenType tokens[MAX_TOKENS];
};

struct FileBuf
{
    u64 size;
    char buf[4 * 1024 * 1024];
};

void parse_token_list(
    struct TokenList* token_list,
    struct FileBuf file_bufs[2]);

const char* get_token_type_str(const TokenType type);
