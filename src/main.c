
////////////////////////////////////////////////////////////////////////////////
// Platform independent.

#include "common.h"

const char* KEYWORDS[] = {
    "auto",
    "break",
    "case",
    "char",
    "const",
    "continue",
    "default",
    "do",
    "double",
    "else",
    "enum",
    "extern",
    "float",
    "for",
    "goto",
    "if",
    "inline",
    "int",
    "long",
    "register",
    "restrict",
    "return",
    "short",
    "signed",
    "sizeof",
    "static",
    "struct",
    "switch",
    "typedef",
    "union",
    "unsigned",
    "void",
    "volatile",
    "while",
    "_Alignas",
    "_Alignof",
    "_Atomic",
    "_Bool",
    "_Complex",
    "_Generic",
    "_Imaginary",
    "_Noreturn",
    "_Static_assert",
    "_Thread_local",
};

struct Cursor
{
    char* cur;
    const char* start;
    const char* end;
};

struct CharSet
{
    char s[128 / 8];
};

struct Token
{
    struct Cursor start;
    struct Cursor end;
};

enum TokenType
{
    TOKEN_UNKNOWN,

    TOKEN_KEYWORD,
    TOKEN_IDENTIFIER,
    TOKEN_CONSTANT,
    TOKEN_STRING_LITERAL,
    TOKEN_PUNCTUATOR,
};

struct FileBuf
{
    u64 size;
    char buf[4 * 1024 * 1024];
};

int memcmp(const void* s1, const void* s2, size_t n);

static inline u64 cstr_len(const char* s)
{
    u64 result = 0;
    while(*s++) result++;
    return result;
}

static inline struct CharSet make_char_set_from_cstr(const char* s)
{
    struct CharSet result = {};
    for(; *s; s++)
    {
        const u64 byte = *s / 8;
        const u64 bit = *s % 8;
        result.s[byte] |= (u8)(1U << bit);
    }
    return result;
}

#define CHAR_SET(S) make_char_set_from_cstr(S)
#define CHAR_NEWLINE '\n'
#define STR_NEWLINE "\n"
#define WHITESPACE_CHAR_SET CHAR_SET(" \t\n\r\f\v")

#define ASSERT_CURSOR_VALID(C) \
    ASSERT((C)->start <= (C)->cur && (C)->cur <= (C)->end, "Cursor out of bounds.");

static inline u64 cursor_is_end(const struct Cursor* cur)
{
    ASSERT_CURSOR_VALID(cur);
    return cur->cur == cur->end;
}

static inline u64 cursor_add(struct Cursor* cur, u64 n)
{
    ASSERT_CURSOR_VALID(cur);
    n = min_u64(n, cur->end - cur->cur);
    cur->cur += n;
    return n;
}

static inline u64 cursor_is_eq(const struct Cursor c0, const struct Cursor c1)
{
    return c0.cur == c1.cur;
}

static inline u64 cursor_diff(const struct Cursor c0, const struct Cursor c1)
{
    ASSERT(c0.cur >= c1.cur, "Cursor diff overflow %lu < %lu", (u64)c0.cur, (u64)c1.cur);
    return c0.cur - c1.cur;
}

// static inline char cursor_get_prev(struct Cursor* cur)
// {
//     ASSERT_CURSOR_VALID(cur);
//     return cur->cur == cur->start ? 0 : *(cur->cur - 1);
// }


static inline char cursor_get_cur(struct Cursor* cur)
{
    ASSERT_CURSOR_VALID(cur);
    return cur->cur == cur->end ? 0 : *cur->cur;
}

static inline u64 cursor_eat_char(struct Cursor* cur, const char c)
{
    ASSERT_CURSOR_VALID(cur);
    return cursor_add(cur, cursor_get_cur(cur) == c);
}    

static inline u64 cursor_eat_str(struct Cursor* cur, const char* s)
{
    ASSERT_CURSOR_VALID(cur);
    u64 ret = 0;

    const u64 s_len = min_u64(cstr_len(s), cur->end - cur->cur);
    if(memcmp(cur->cur, s, s_len) == 0)
    {
        ret += cursor_add(cur, s_len);
    }    
    return ret;
}    

static inline u64 cursor_eat_until_char(struct Cursor* cur, const char c)
{
    ASSERT_CURSOR_VALID(cur);
    u64 ret = 0;

    while(!cursor_is_end(cur) && cursor_get_cur(cur) != c)
    {
        ret += cursor_add(cur, 1);
    }

    return ret;
}

static inline u64 cursor_eat_until_str(struct Cursor* cur, const char* s)
{
    ASSERT_CURSOR_VALID(cur);
    struct Cursor init_cur = *cur;

    while(!cursor_is_end(cur))
    {
        struct Cursor tmp = *cur;
        if(cursor_eat_str(&tmp, s))
        {
            break;
        }
        cursor_add(cur, 1);
    }

    return cursor_diff(*cur, init_cur);
}

static inline u64 cursor_eat_past_str(struct Cursor* cur, const char* s)
{
    ASSERT_CURSOR_VALID(cur);
    struct Cursor init_cur = *cur;

    while(!cursor_is_end(cur))
    {
        if(cursor_eat_str(cur, s))
        {
            break;
        }
        cursor_add(cur, 1);
    }

    return cursor_diff(*cur, init_cur);
}

static inline u64 cursor_eat_past_char_set(struct Cursor* cur, const struct CharSet char_set)
{
    ASSERT_CURSOR_VALID(cur);
    u64 ret = 0;

    while(!cursor_is_end(cur))
    {
        char c = cursor_get_cur(cur);
        const u64 byte = c / 8;
        const u64 bit = c % 8;
        if(!(char_set.s[byte] & (1U << bit)))
        {
            break;
        }
        ret += cursor_add(cur, 1);
    }

    return ret;
}

static inline u64 cursor_eat_until_char_set(struct Cursor* cur, const struct CharSet char_set)
{
    ASSERT_CURSOR_VALID(cur);
    u64 ret = 0;

    while(!cursor_is_end(cur))
    {
        char c = cursor_get_cur(cur);
        const u64 byte = c / 8;
        const u64 bit = c % 8;
        if(char_set.s[byte] & (1U << bit))
        {
            break;
        }
        ret += cursor_add(cur, 1);
    }

    return ret;
}

static inline u64 cursor_eat_comment(struct Cursor* cur)
{
    const struct Cursor init_cur = *cur;

    if(cursor_eat_str(cur, "//"))
    {
        cursor_eat_until_char(cur, CHAR_NEWLINE);
        return cursor_diff(*cur, init_cur);
    }

    if(cursor_eat_str(cur, "/*"))
    {
        cursor_eat_past_str(cur, "*/");
        return cursor_diff(*cur, init_cur);
    }

    return 0;
}

static inline u64 cursor_eat_identifier(struct Cursor* cur)
{
    const struct Cursor init_cur = *cur;

    if(cursor_eat_past_char_set(cur, CHAR_SET("_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")))
    {
        cursor_eat_past_char_set(cur, CHAR_SET("_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"));
    }

    return cursor_diff(*cur, init_cur);
}

static inline u64 cursor_eat_constant(struct Cursor* cur)
{
    const struct Cursor init_cur = *cur;

    // Examples:
    //
    // Floating point:
    //     15.75
    //     .75
    //     75.
    //     1.575E1
    //     1575e-2
    //     25E-4
    //     15.e-4
    //
    // Decimal:
    //     1024
    //
    // Binary:
    //     0b01
    //     0B01
    //
    // Octal:
    //     01
    //     010
    //
    // Hex:
    //     0xab
    //     0xAB
    //     0Xab
    //     0XAB
    //
    // Integer suffixes:
    //     <constant>U
    //     <constant>UL
    //     <constant>ULLo
    //     <constant>L
    //     <constant>LL

    // Float constant.
    {
        struct Cursor tmp = *cur;
        if(cursor_eat_past_char_set(&tmp, CHAR_SET("0123456789")))
        {
            if(cursor_eat_char(&tmp, '.'))
            {
                cursor_eat_past_char_set(&tmp, CHAR_SET("0123456789"));
                const char c = cursor_get_cur(&tmp);
                cursor_add(&tmp, c == 'f' || c == 'F' || c == 'l' || c == 'L');

                *cur = tmp;
                return cursor_diff(*cur, init_cur);
            }
        }

        if(cursor_eat_char(&tmp, '.'))
        {
            if(cursor_eat_past_char_set(&tmp, CHAR_SET("0123456789")))
            {
                const char c = cursor_get_cur(&tmp);
                cursor_add(&tmp, c == 'f' || c == 'F' || c == 'l' || c == 'L');

                *cur = tmp;
                return cursor_diff(*cur, init_cur);
            }
        }
    }

    // Decimal constant.
    if(cursor_eat_past_char_set(cur, CHAR_SET("0123456789")))
    {
        return cursor_diff(*cur, init_cur);
    }

    // Charactor constant.
    if(cursor_eat_char(cur, '\''))
    {
        cursor_eat_until_char_set(cur, CHAR_SET("'" STR_NEWLINE));

        const char cur_char = cursor_get_cur(cur);
        if(cur_char == CHAR_NEWLINE)
        {
            // TODO(mfritz) Signal error here.
        }

        cursor_add(cur, 1);

        return cursor_diff(*cur, init_cur);
    }

    return 0;
}

static inline u64 cursor_eat_string_literal(struct Cursor* cur)
{
    const struct Cursor init_cur = *cur;

    if(cursor_eat_char(cur, '"')) {}
    else if(cursor_eat_str(cur, "u8\"")) {}
    else if(cursor_eat_str(cur, "u\"")) {}
    else if(cursor_eat_str(cur, "U\"")) {}
    else if(cursor_eat_str(cur, "L\"")) {}

    if(cursor_is_eq(*cur, init_cur))
    {
        return 0;
    }
    
    u64 finished = 0;
    while(!finished || cursor_is_end(cur))
    {
        cursor_eat_until_char_set(cur, CHAR_SET("\"" STR_NEWLINE));

        const char cur_char = cursor_get_cur(cur);
        if(cur_char == CHAR_NEWLINE)
        {
            // TODO(mfritz): Error case. Should signal an invalid string literal.
            finished = 1;
        }
        else if(cur_char == '"')
        {
            finished = 1;
        }
        
        cursor_add(cur, 1);
    }

    return cursor_diff(*cur, init_cur);
}

static inline u64 cursor_eat_punctuator(struct Cursor* cur)
{
    if(cursor_eat_str(cur, "%%:%%:")) return 4;
    if(cursor_eat_str(cur, "...")) return 3;
    if(cursor_eat_str(cur, "<<=")) return 3;
    if(cursor_eat_str(cur, ">>=")) return 3;
    if(cursor_eat_str(cur, "->")) return 2;
    if(cursor_eat_str(cur, "++")) return 2;
    if(cursor_eat_str(cur, "--")) return 2;
    if(cursor_eat_str(cur, "<<")) return 2;
    if(cursor_eat_str(cur, ">>")) return 2;
    if(cursor_eat_str(cur, "<=")) return 2;
    if(cursor_eat_str(cur, ">=")) return 2;
    if(cursor_eat_str(cur, "==")) return 2;
    if(cursor_eat_str(cur, "!=")) return 2;
    if(cursor_eat_str(cur, "&&")) return 2;
    if(cursor_eat_str(cur, "||")) return 2;
    if(cursor_eat_str(cur, "*=")) return 2;
    if(cursor_eat_str(cur, "/=")) return 2;
    if(cursor_eat_str(cur, "%%=")) return 2;
    if(cursor_eat_str(cur, "+=")) return 2;
    if(cursor_eat_str(cur, "-=")) return 2;
    if(cursor_eat_str(cur, "##")) return 2;
    if(cursor_eat_str(cur, "<:")) return 2;
    if(cursor_eat_str(cur, ":>")) return 2;
    if(cursor_eat_str(cur, "<%%")) return 2;
    if(cursor_eat_str(cur, "%%>")) return 2;
    if(cursor_eat_str(cur, "%%:")) return 2;
    if(cursor_eat_str(cur, "&=")) return 2;
    if(cursor_eat_str(cur, "^=")) return 2;
    if(cursor_eat_str(cur, "|=")) return 2;
    if(cursor_eat_char(cur, '[')) return 1;
    if(cursor_eat_char(cur, ']')) return 1;
    if(cursor_eat_char(cur, '(')) return 1;
    if(cursor_eat_char(cur, ')')) return 1;
    if(cursor_eat_char(cur, '{')) return 1;
    if(cursor_eat_char(cur, '}')) return 1;
    if(cursor_eat_char(cur, '.')) return 1;
    if(cursor_eat_char(cur, '&')) return 1;
    if(cursor_eat_char(cur, '*')) return 1;
    if(cursor_eat_char(cur, '+')) return 1;
    if(cursor_eat_char(cur, '-')) return 1;
    if(cursor_eat_char(cur, '~')) return 1;
    if(cursor_eat_char(cur, '!')) return 1;
    if(cursor_eat_char(cur, '/')) return 1;
    if(cursor_eat_char(cur, '%')) return 1;
    if(cursor_eat_char(cur, '<')) return 1;
    if(cursor_eat_char(cur, '>')) return 1;
    if(cursor_eat_char(cur, '^')) return 1;
    if(cursor_eat_char(cur, '|')) return 1;
    if(cursor_eat_char(cur, '?')) return 1;
    if(cursor_eat_char(cur, ':')) return 1;
    if(cursor_eat_char(cur, ';')) return 1;
    if(cursor_eat_char(cur, '=')) return 1;
    if(cursor_eat_char(cur, ',')) return 1;
    if(cursor_eat_char(cur, '#')) return 1;

    return 0;
}


////////////////////////////////////////////////////////////////////////////////



////////////////////////////////////////////////////////////////////////////////
// Platform specific.

#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include <unistd.h>

#define LOG(FMT, ...) log_fn((__FILE__ ":" LINE_STRING "  " FMT "\n"), ##__VA_ARGS__)
#define LOG_ERROR(FMT, ...) log_error_fn((__FILE__ ":" LINE_STRING " ERROR  " FMT "\n"), ##__VA_ARGS__)

void log_fn(const char* msg, ...)
{
    va_list args;
    va_start(args, msg);
    vfprintf(stdout, msg, args);
    va_end(args);
}

void log_error_fn(const char* msg, ...)
{
    va_list args;
    va_start(args, msg);
    vfprintf(stderr, msg, args);
    va_end(args);
}

void assert_fn(const u64 c, const char* msg, ...)
{
    if(!c)
    {
        va_list args;
        va_start(args, msg);
        vfprintf(stderr, msg, args);
        va_end(args);
        fflush(stdout);
        fflush(stderr);
        exit(1);
    }
}

static u64 read_file(void* buf, u64 buf_size, const char* path)
{
    int fd = open(path, O_RDONLY);
    if(fd == -1)
    {
        LOG_ERROR("'open' '%s' %s", path, strerror(errno));
        return 0;
    }

    int ret = read(fd, buf, buf_size);
    if(ret == -1)
    {
        LOG_ERROR("'read' %s", strerror(errno));
        return 0;
    }

    const u64 num_read = ret;

    u8 tmp;
    ret = read(fd, &tmp, 1);
    if(ret == -1)
    {
        LOG_ERROR("'read' %s", strerror(errno));
        return 0;
    }

    if(ret > 0)
    {
        LOG_ERROR("File '%s' too large.", path);
        return 0;
    }

    close(fd);

    return num_read;
}

static inline struct Cursor cursor_from_file_buf(struct FileBuf* file_buf)
{
    struct Cursor result = {
        .start = file_buf->buf,
        .cur = file_buf->buf,
        .end = file_buf->buf + file_buf->size,
    };
    return result;
}

static inline void swap_file_buf(struct FileBuf** a, struct FileBuf** b)
{
    struct FileBuf* tmp = *a;
    *a = *b;
    *b = tmp;
}

#define MAX_TOKENS (1024*1024)
struct Memory
{
    struct FileBuf file_bufs[2];

    u64 num_tokens;
    struct Token tokens[MAX_TOKENS];
    enum TokenType token_types[MAX_TOKENS];
};

struct Memory* g_memory;

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;

    g_memory = (struct Memory*)aligned_alloc(4096, sizeof(struct Memory));

    struct FileBuf* file_buf = &g_memory->file_bufs[0];

    //const char* file = "/home/mfritz/scratch/test.c";
    const char* file = "/home/mfritz/projects/game2/src/platform_win32/platform_win32_render.c";
    file_buf->size = read_file(file_buf->buf, sizeof(file_buf->buf), file);
    if(file_buf->size == 0)
    {
        LOG_ERROR("Empty file.");
        return 1;
    }

    struct FileBuf* file_buf_front = file_buf;
    struct FileBuf* file_buf_back = &g_memory->file_bufs[1];

    {
        // https://learn.microsoft.com/en-us/cpp/c-language/lexical-grammar?view=msvc-170
        // https://learn.microsoft.com/en-us/cpp/preprocessor/phases-of-translation?view=msvc-170

        // Replace all '\r\n' with CHAR_NEWLINE.
        {
            struct Cursor cur = cursor_from_file_buf(file_buf_front);

            char* dst = file_buf_back->buf;
            while(!cursor_is_end(&cur))
            {
                struct Cursor precur = cur;
                const u64 num = cursor_eat_until_str(&cur, "\r\n");
                memcpy(dst, precur.cur, num);
                dst += num;
                if(cursor_get_cur(&cur) == '\r')
                {
                    *dst = CHAR_NEWLINE;
                    dst++;
                    cursor_eat_str(&cur, "\r\n");
                }
            }
            file_buf_back->size = dst - file_buf_back->buf;
        }

        swap_file_buf(&file_buf_front, &file_buf_back);
        
        // Replace all '\r' with CHAR_NEWLINE inline.
        {
            for(struct Cursor cur = cursor_from_file_buf(file_buf_front);
                !cursor_is_end(&cur);
                cursor_add(&cur, 1))
            {
                const char c = cursor_get_cur(&cur);
                *cur.cur = c == '\r' ? CHAR_NEWLINE : c;
            }
        }

        // Splice file lines into logical lines (delete all "\\" STR_NEWLINE).
        {
            struct Cursor cur = cursor_from_file_buf(file_buf_front);

            char* dst = file_buf_back->buf;
            while(!cursor_is_end(&cur))
            {
                struct Cursor precur = cur;
                const u64 num = cursor_eat_until_str(&cur, "\\" STR_NEWLINE);
                memcpy(dst, precur.cur, num);
                dst += num;
                cursor_eat_str(&cur, "\\" STR_NEWLINE);
            }
            file_buf_back->size = dst - file_buf_back->buf;
        }

        swap_file_buf(&file_buf_front, &file_buf_back);

        // Turn all comments into whitespace inline.
        {
            struct Cursor cur = cursor_from_file_buf(file_buf_front);

            while(!cursor_is_end(&cur))
            {
                const struct Cursor precur = cur;
                const u64 num = cursor_eat_comment(&cur);
                memset(precur.cur, ' ', num);
                cursor_add(&cur, num == 0 ? 1 : 0);
            }
        }

        struct Token* tokens = g_memory->tokens;
        enum TokenType* token_types = g_memory->token_types;
        u64 num_tokens = 0;
        
        struct Cursor cur = cursor_from_file_buf(file_buf_front);
        cursor_eat_past_char_set(&cur, WHITESPACE_CHAR_SET);
        while(!cursor_is_end(&cur))
        {
            const struct Cursor precur = cur;
            enum TokenType token_type = TOKEN_UNKNOWN;
            if(cursor_eat_identifier(&cur))
            {
                token_type = TOKEN_IDENTIFIER;
            }
            else if(cursor_eat_constant(&cur))
            {
                token_type = TOKEN_CONSTANT;
            }
            else if(cursor_eat_string_literal(&cur))
            {
                token_type = TOKEN_STRING_LITERAL;
            }
            else if(cursor_eat_punctuator(&cur))
            {
                token_type = TOKEN_PUNCTUATOR;
            }
            else
            {
                ASSERT(cursor_is_end(&cur), "Unknown char %c (0x%02X)", *cur.cur, (u32)(*cur.cur));
            }

            struct Token* cur_token = tokens + num_tokens;
            cur_token->start = precur;
            cur_token->end = cur;
            token_types[num_tokens] = token_type;
            num_tokens++;

            cursor_eat_past_char_set(&cur, WHITESPACE_CHAR_SET);
        }

        g_memory->num_tokens = num_tokens;
    }

    
    for(u64 i_token = 0; i_token < g_memory->num_tokens; i_token++)
    {
        const struct Token* token = &g_memory->tokens[i_token];
        char buf[256] = {};
        memcpy(buf, token->start.cur, min_u64(token->end.cur - token->start.cur, sizeof(buf) - 1));
        const char* token_type_strs[] = {
            "UNKNOWN",
            "KEYWORD",
            "IDENTIFIER",
            "CONSTANT",
            "STRING_LITERAL",
            "PUNCTUATOR",
        };
        const enum TokenType token_type = g_memory->token_types[i_token];
        printf("/* %s */ %s \n", token_type_strs[token_type], buf);
        //printf("%s ", buf);
    }


    return 0;
}

////////////////////////////////////////////////////////////////////////////////
