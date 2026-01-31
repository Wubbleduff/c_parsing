
////////////////////////////////////////////////////////////////////////////////
// Platform independent.

#include "common.h"
#include "token.h"

typedef struct
{
    u64 raw;
} TokenId;

static TokenType next_token(TokenId* token_id, const struct TokenList* token_list)
{
    ASSERT(token_id->raw <= token_list->num_tokens, "token_id out of bounds %lu.", token_id->raw);

    (*token_id).raw = min_u64(token_id->raw + 1, token_list->num_tokens);

    const u64 at_end = token_id->raw == token_list->num_tokens;
    
    const TokenType result =
        at_end
        ? TOKEN_END
        : token_list->tokens[token_id->raw];

    return result;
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

struct Memory
{
    struct FileBuf file_bufs[2];

    struct TokenList token_list;
};

struct Memory* g_memory;

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;

    g_memory = (struct Memory*)aligned_alloc(4096, sizeof(struct Memory));

    struct FileBuf* file_buf = &g_memory->file_bufs[0];

    const char* file = "/home/mfritz/scratch/test.c";
    //const char* file = "/home/mfritz/projects/game2/src/platform_win32/platform_win32_render.c";
    file_buf->size = read_file(file_buf->buf, sizeof(file_buf->buf), file);
    if(file_buf->size == 0)
    {
        LOG_ERROR("Empty file.");
        return 1;
    }

    parse_token_list(&g_memory->token_list, g_memory->file_bufs);

    const struct TokenList* token_list = &g_memory->token_list;

    // for(u64 i_token = 0; i_token < g_memory->token_list.num_tokens; i_token++)
    // {
    //     const struct TokenStr* token_str = &g_memory->token_list.token_strs[i_token];
    //     char buf[256] = {};
    //     memcpy(buf, token_str->start.cur, min_u64(token_str->end.cur - token_str->start.cur, sizeof(buf) - 1));
        
    //     const TokenType token_type = g_memory->token_list.tokens[i_token];
    //     printf("%32s : %s \n", get_token_type_str(token_type), buf);
    // }







    ASSERT(token_list->num_tokens > 0, "Assuming non empty file.");
    TokenId cur_token_id = {0};
    TokenType cur_token = token_list->tokens[cur_token_id.raw];
    while(cur_token != TOKEN_END)
    {

        // Declarations / definitions
        {
            //       int  a;
            // const int  a;
            // const int *a;
            // const int *const a;
            // const int *const a;
    
            // 1. consume all type qualifiers
            // 2. consume all type specifiers
            // 3. consume all declarators

            u8 res_type_flags = 0;

            enum DeclType
            {
                DECL_PRIMITIVE,
                DECL_STRUCT,
                DECL_ENUM,
                DECL_TYPEDEF,
            } res_decl_type;

            struct TokenStr res_decl_name;
            
            TokenType token = cur_token;
            TokenId token_id = cur_token_id;

            while(token == TOKEN_CONST ||
                token == TOKEN_VOLATILE)
            {
                res_type_flags |= (token == TOKEN_CONST)    << 0U;
                res_type_flags |= (token == TOKEN_VOLATILE) << 1U;

                token = next_token(&token_id, token_list);
            }

            if(token == TOKEN_STRUCT)
            {
            }
            else if(token == TOKEN_ENUM)
            {
            }
            else if(token == TOKEN_TYPEDEF)
            {
            }
            else if(token == TOKEN_IDENTIFIER)
            {
                // Potentially a typedef'd type.
            }
            else
            {
                // Must be a primitive.

                u64 mask = 0;

                #define MASK_CHAR_POS 0ULL
                #define MASK_INT_POS 1ULL
                #define MASK_FLOAT_POS 2ULL
                #define MASK_DOUBLE_POS 3ULL

                #define MASK_SIGNED_POS 4ULL
                #define MASK_UNSIGNED_POS 5ULL
                #define MASK_SHORT_POS 6ULL
                #define MASK_LONG_POS 7ULL
                #define MASK_LONG_LONG_POS 8ULL


                #define MASK_CHAR (1ULL << MASK_CHAR_POS)
                #define MASK_INT (1ULL << MASK_INT_POS)
                #define MASK_FLOAT (1ULL << MASK_FLOAT_POS)
                #define MASK_DOUBLE (1ULL << MASK_DOUBLE_POS)

                #define MASK_SIGNED (1ULL << MASK_SIGNED_POS)
                #define MASK_UNSIGNED (1ULL << MASK_UNSIGNED_POS)
                #define MASK_SHORT (1ULL << MASK_SHORT_POS)
                #define MASK_LONG (1ULL << MASK_LONG_POS)
                #define MASK_LONG_LONG (1ULL << MASK_LONG_LONG_POS)


                while(
                    token == TOKEN_CHAR ||
                    token == TOKEN_INT ||
                    token == TOKEN_FLOAT ||
                    token == TOKEN_DOUBLE ||
                    token == TOKEN_SIGNED ||
                    token == TOKEN_UNSIGNED ||
                    token == TOKEN_SHORT ||
                    token == TOKEN_LONG)
                {
                    mask |= (token == TOKEN_CHAR)     << MASK_CHAR_POS;
                    mask |= (token == TOKEN_INT)      << MASK_INT_POS;
                    mask |= (token == TOKEN_FLOAT)    << MASK_FLOAT_POS;
                    mask |= (token == TOKEN_DOUBLE)   << MASK_DOUBLE_POS;
                    mask |= (token == TOKEN_SIGNED)   << MASK_SIGNED_POS;
                    mask |= (token == TOKEN_UNSIGNED) << MASK_UNSIGNED_POS;
                    mask |= (token == TOKEN_SHORT)    << MASK_SHORT_POS;
                    mask |= (token == TOKEN_LONG)     << MASK_LONG_POS;
                    mask |= ((mask & MASK_LONG) && token == TOKEN_LONG) << MASK_LONG_LONG_POS;

                    token = next_token(&token_id, token_list);
                }

                switch(mask)
                {
                    case MASK_CHAR: { }
                    case MASK_CHAR | MASK_SIGNED: { }
                    case MASK_CHAR | MASK_UNSIGNED: { }

                    case MASK_INT: { }
                    case MASK_INT | MASK_SIGNED: { }
                    case MASK_INT | MASK_SIGNED | MASK_SHORT: { }
                    case MASK_INT | MASK_SIGNED | MASK_LONG: { }
                    case MASK_INT | MASK_SIGNED | MASK_LONG_LONG: { }
                    case MASK_INT | MASK_UNSIGNED: { }
                    case MASK_INT | MASK_UNSIGNED | MASK_SHORT: { }
                    case MASK_INT | MASK_UNSIGNED | MASK_LONG: { }
                    case MASK_INT | MASK_UNSIGNED | MASK_LONG_LONG: { }

                    case MASK_FLOAT: { }

                    case MASK_DOUBLE: { }
                    case MASK_DOUBLE | MASK_LONG: { }
                }

                

                res_decl_name = token_list->token_strs[token_id.raw];

            }

            token = next_token(&token_id, token_list);
            res_decl_name = token_list->token_strs[token_id.raw];

            char buf[256] = {};
            memcpy(buf, res_decl_name.start.cur, res_decl_name.end.cur - res_decl_name.start.cur);
            printf("DECL: is_const: %lu, is_volatile: %lu, type: %s, name: %s\n",
                (u64)((res_type_flags & 1U) != 0),
                (u64)((res_type_flags & 2U) != 0),
                get_token_type_str(res_decl_type),
                buf
            );

            token = next_token(&token_id, token_list);

            if(token == TOKEN_ASSIGN)
            {
                while(token != TOKEN_SEMICOLON)
                {
                    token = next_token(&token_id, token_list);
                }
            }
            token = next_token(&token_id, token_list);

            cur_token_id = token_id;
            cur_token = token;

        }
    }

    return 0;
}

////////////////////////////////////////////////////////////////////////////////
