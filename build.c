
////////////////////////////////////////////////////////////////////////////////
//
// $CC build.c -o run_build && ./run_build
//
////////////////////////////////////////////////////////////////////////////////

const char* program_name = "my_editor";

struct Build
{
    const char* name;

    const char* cc_cmd;

    int num_cc_flags;
    const char* cc_flags[256];

    const char* link_cmd;

    int num_link_flags;
    const char* link_flags[256];

    int num_libs;
    const char* libs[256];
};


#define COMMON_COMPILE_FLAGS "-c", "-Wall", "-Wextra", "-Werror", /*"-std=c23",*/ "-march=skylake", "-fcolor-diagnostics", "-Isrc"
#define DEBUG_COMPILE_FLAGS "-O0", "-g", "-DDEBUG"
#define RELEASE_COMPILE_FLAGS "-O3"
#define COMMON_LINKER_FLAGS "-static"
#define LIBS ""

#define ARRAY_INIT(TYPE, NAME, ...) .num_##NAME = (sizeof( (TYPE[]) { __VA_ARGS__ } ) / sizeof(TYPE)), .NAME = { __VA_ARGS__ }
struct Build build[] =
{
    {
        .name = "clang_debug",

        .cc_cmd = "/usr/bin/clang",
        ARRAY_INIT(
            const char*,
            cc_flags,
            COMMON_COMPILE_FLAGS,
            DEBUG_COMPILE_FLAGS,
        ),

        .link_cmd = "/usr/bin/clang",
        ARRAY_INIT(
            const char*,
            link_flags,
            COMMON_LINKER_FLAGS,
        ),

        ARRAY_INIT(
            const char*,
            libs,
            LIBS,
        ),
    },

    {
        .name = "clang_release",

        .cc_cmd = "/usr/bin/clang",
        ARRAY_INIT(
            const char*,
            cc_flags,
            COMMON_COMPILE_FLAGS,
            RELEASE_COMPILE_FLAGS,
        ),

        .link_cmd = "/usr/bin/clang",
        ARRAY_INIT(
            const char*,
            link_flags,
            COMMON_LINKER_FLAGS,
        ),
        
        ARRAY_INIT(
            const char*,
            libs,
            LIBS
        ),
    },    
};




////////////////////////////////////////////////////////////////////////////////
// Impl

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <dirent.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

// Pass -DPRINT_CMDS when compiling or uncomment here.
// #define PRINT_CMDS

#define MAX_SRC 1024

struct Pipe
{
    union
    {
        struct { int rw[2]; };
        struct { int read; int write; };
    };
};

#define STRINGIFY(x) STRINGIFY2(x)
#define STRINGIFY2(x) #x
#define LINE_STRING STRINGIFY(__LINE__)
void assert_fn(const u64 c, const char* msg, ...)
{
    if(!c)
    {
        va_list args;
        va_start(args, msg);
        vfprintf(stderr, msg, args);
        va_end(args);
        exit(1);
    }
}
#define ASSERT(C, FMT, ...) assert_fn((u64)(C), (__FILE__ ":" LINE_STRING "  BUILD PROGRAM FAIL: " FMT), ##__VA_ARGS__)

#define ARRAY_COUNT(A) (sizeof(A) / sizeof((A)[0]))

void run_cmd(const char* cmd)
{
#ifdef PRINT_CMDS
    printf("*** %s\n", cmd);
#endif
    int ret = system(cmd);
    ASSERT(ret != -1, "'system' '%s' error: '%s'", cmd, strerror(errno));
}

typedef struct String256Tag
{
    u8 len;
    char s[255];
} String256;

String256 make_str(const char* s)
{
    String256 result;
    const u64 len = strlen(s);
    ASSERT(len < 255, "make_str overflow.");
    result.len = len;
    memcpy(result.s, s, len + 1);
    return result;
}

String256 str_concat_str(const String256 s0, const String256 s1)
{
    String256 result;
    const u64 len = s0.len + s1.len;
    ASSERT(len < 255, "str_concat_str overflow.");
    result.len = len;
    memcpy(result.s, s0.s, s0.len);
    memcpy(result.s + s0.len, s1.s, s1.len);
    result.s[len] = 0;
    return result;
}

String256 str_concat_cstr(const String256 s0, const char* s1)
{
    String256 result;
    const u64 s1_len = strlen(s1);
    const u64 len = s0.len + s1_len;
    ASSERT(len < 255, "str_concat_cstr overflow.");
    result.len = len;
    memcpy(result.s, s0.s, s0.len);
    memcpy(result.s + s0.len, s1, s1_len);
    result.s[len] = 0;
    return result;
}

u64 str_rfind_char(const String256 s, const char c)
{
    u64 result = (u64)-1;
    if(!s.len)
    {
        return result;
    }
    for(u64 i = 0; i < s.len; i++)
    {
        result = s.s[i] == c ? i : result;
    }
    return result;
}

u8 str_begins_with_cstr(const String256 s0, const char* s1)
{
    const u64 s1_len = strlen(s1);
    return strncmp(s0.s, s1, s1_len) == 0;
}

u8 str_ends_with_cstr(const String256 s0, const char* s1)
{
    const u64 s1_len = strlen(s1);
    if(s1_len > s0.len)
    {
        return 0;
    }
    return strncmp(s0.s + s0.len - s1_len, s1, s1_len) == 0;
}

String256 str_slice_left(const String256 s, const u64 pos)
{
    ASSERT(pos <= s.len, "str_slice_left overflow %llu", pos);
    String256 result = s;
    result.len = pos;
    result.s[pos] = 0;
    return result;
}

String256 str_slice_right(const String256 s, const u64 pos)
{
    ASSERT(pos < s.len, "str_slice_right overflow %llu", pos);
    String256 result;
    const u8 len = (u8)(s.len - pos);
    memcpy(result.s, s.s + pos, len);
    result.len = len;
    result.s[len] = 0;
    return result;
}

#define MAKE_STRING256(S) { .len = ARRAY_COUNT(S) - 1, .s = S, }

void find_src_recurse(
    u64* r_num_src,
    String256* r_src,
    const u64 max_r_num_src,
    const String256 dir)
{
    DIR* pdir = opendir(dir.s);
    ASSERT(pdir, "'opendir' '%s' %s", dir.s, strerror(errno));

    struct dirent* entry;
    while((entry = readdir(pdir)) != NULL)
    {
        String256 d_name = make_str(entry->d_name);
        String256 path = str_concat_cstr(dir, "/");
        path = str_concat_str(path, d_name);

        if (entry->d_type == DT_DIR)
        {
            // NOTE: Will also skip hidden directories.
            if(str_begins_with_cstr(d_name, ".") || str_begins_with_cstr(d_name, ".."))
            {
                continue;
            }
            find_src_recurse(r_num_src, r_src, max_r_num_src, dir);
        }
        else
        {
            ASSERT(*r_num_src < MAX_SRC, "src files overflow.");
            r_src[*r_num_src] = path;
            (*r_num_src)++;
        }
    }
    closedir(pdir);
}

void make_dirs(String256 path)
{
    for(u64 i = 0; i < path.len; i++)
    {
        if(path.s[i] == '/')
        {
            const char c = path.s[i];
            path.s[i] = 0;
            const int ret = mkdir(path.s, S_IRWXU);
            if(ret == -1)
            {
                ASSERT(errno == EEXIST, "'mkdir' '%s' %s", path.s, strerror(errno));
            }
            path.s[i] = c;
        }
    }
}


int main()
{
    int exit_code = EXIT_SUCCESS;
    int ret;
    String256 src_dir = MAKE_STRING256("src");

    u64 num_src = 0;
    String256* src = (String256*)calloc(MAX_SRC * sizeof(String256), 1);
    find_src_recurse(
        &num_src,
        src,
        MAX_SRC,
        src_dir
    );

    u64 num_c_files = 0;
    String256* c_files = (String256*)calloc(MAX_SRC * sizeof(String256), 1);

    u64 num_obj_files = 0;
    String256* obj_files = (String256*)calloc(MAX_SRC * sizeof(String256), 1);

    // Get files of each type.
    for(u64 i = 0; i < num_src; i++)
    {
        const String256 src_path = src[i];
        ASSERT(str_begins_with_cstr(src_path, "src/"), "Expected 'src/' in beginning of src file '%s'", src[i].s);

        if(str_ends_with_cstr(src_path, ".c"))
        {
            ASSERT(num_c_files <= MAX_SRC, "c_files overflow.");
            c_files[num_c_files] = src_path;
            num_c_files++;
        }
    }
    
    u32 compile_error = 0;

    // Build C files for each build config.
    for(u64 i_build = 0; i_build < ARRAY_COUNT(build); i_build++)
    {
        const struct Build* cur_build = &build[i_build];

        num_obj_files = 0;

        String256 inter_dir = MAKE_STRING256("build/intermediate_");
        inter_dir = str_concat_cstr(inter_dir, cur_build->name);
        inter_dir = str_concat_cstr(inter_dir, "/");

        String256 deploy_dir = MAKE_STRING256("build/deploy_");
        deploy_dir = str_concat_cstr(deploy_dir, cur_build->name);
        deploy_dir = str_concat_cstr(deploy_dir, "/");

        u64 num_compiles = 0;
        pid_t compile_procs[MAX_SRC];
        struct Pipe compile_stdouts[MAX_SRC];
        struct Pipe compile_stderrs[MAX_SRC];

        for(u64 i_src = 0; i_src < num_c_files; i_src++)
        {
            const String256 c_file = c_files[i_src];

            String256 obj_path = str_concat_str(inter_dir, c_file);
            obj_path = str_concat_cstr(str_slice_left(obj_path, str_rfind_char(obj_path, '.')), ".o");

            ASSERT(num_obj_files < MAX_SRC, "obj_files overflow.");
            obj_files[num_obj_files] = obj_path;
            num_obj_files++;

            make_dirs(obj_path);

            u64 num_cc_flags = 0;
            const char* cc_flags[256 + MAX_SRC];

            {
                cc_flags[num_cc_flags] = cur_build->cc_cmd;
                num_cc_flags++;
            }

            {
                ASSERT(num_cc_flags + cur_build->num_cc_flags < ARRAY_COUNT(cc_flags), "cc_flags overflow.");
                memcpy(&cc_flags[num_cc_flags], cur_build->cc_flags, cur_build->num_cc_flags * sizeof(cc_flags[0]));
                num_cc_flags += cur_build->num_cc_flags;
            }

            {
                ASSERT(num_cc_flags < ARRAY_COUNT(cc_flags), "cc_flags overflow.");
                cc_flags[num_cc_flags] = "-o";
                num_cc_flags++;
            }
            {
                ASSERT(num_cc_flags < ARRAY_COUNT(cc_flags), "cc_flags overflow.");
                cc_flags[num_cc_flags] = &obj_path.s[0];
                num_cc_flags++;
            }

            {
                ASSERT(num_cc_flags < ARRAY_COUNT(cc_flags), "cc_flags overflow.");
                cc_flags[num_cc_flags] = &c_file.s[0];
                num_cc_flags++;
            }

            {
                ASSERT(num_cc_flags < ARRAY_COUNT(cc_flags), "cc_flags overflow.");
                cc_flags[num_cc_flags] = NULL;
            }

            printf("Compiling '%s'\n", c_file.s);
            fflush(stdout);

            struct Pipe stdout_pipe;
            ret = pipe(stdout_pipe.rw);
            ASSERT(ret != -1, "'pipe' %s", strerror(errno));

            struct Pipe stderr_pipe;
            ret = pipe(stderr_pipe.rw);
            ASSERT(ret != -1, "'pipe' %s", strerror(errno));

#ifdef PRINT_CMDS
            {
                printf("*** ");
                for(u64 i = 0; i < num_cc_flags; i++)
                {
                    printf("%s ", cc_flags[i]);
                }
                printf("\n");
            }
#endif

            pid_t cpid = fork();
            switch(cpid)
            {
                // Error.
                case -1:
                {
                    ASSERT(0, "'fork' %s", strerror(errno));
                    break;
                }

                // Child.
                case 0:
                {
                    ret = close(stdout_pipe.read);
                    ASSERT(ret != -1, "'close' %s", strerror(errno));

                    ret = dup2(stdout_pipe.write, STDOUT_FILENO);
                    ASSERT(ret != -1, "'dup2' %s", strerror(errno));

                    ret = close(stderr_pipe.read);
                    ASSERT(ret != -1, "'close' %s", strerror(errno));
            
                    ret = dup2(stderr_pipe.write, STDERR_FILENO);
                    ASSERT(ret != -1, "'dup2' %s", strerror(errno));
            
                    ret = execv(cur_build->cc_cmd, (char *const *)cc_flags);
                    ASSERT(ret != -1, "'execv' %s", strerror(errno));

                    break;
                }

                // Parent.
                default:
                {
                    ret = close(stdout_pipe.write);
                    ASSERT(ret != -1, "'close' %s", strerror(errno));

                    ret = close(stderr_pipe.write);
                    ASSERT(ret != -1, "'close' %s", strerror(errno));

                    compile_procs[num_compiles] = cpid;
                    compile_stdouts[num_compiles] = stdout_pipe;
                    compile_stderrs[num_compiles] = stderr_pipe;
                    num_compiles++;
                }
            }
        }

        // Wait for processes to finish in order. This is a simple but inefficient way to keep
        // output ordered.
        for(u64 i_proc = 0; i_proc < num_compiles; i_proc++)
        {
            const pid_t cpid = compile_procs[i_proc];
            const struct Pipe stdout_pipe = compile_stdouts[i_proc];
            const struct Pipe stderr_pipe = compile_stderrs[i_proc];

            // Wait for this process to finish while draining its output pipe.
            ssize_t read_result = -1;
            String256 buf;
            do
            {
                read_result = read(stdout_pipe.read, &buf.s, ARRAY_COUNT(buf.s) - 1);
                ASSERT(read_result != -1, "'read' %s", strerror(errno));
                buf.s[read_result] = 0;
                fprintf(stdout, "%s", buf.s);
                fflush(stdout);
            }
            while(read_result > 0);
        
            ret = close(stdout_pipe.read);
            ASSERT(ret != -1, "'close' %s", strerror(errno));

            do
            {
                read_result = read(stderr_pipe.read, &buf.s, ARRAY_COUNT(buf.s) - 1);
                ASSERT(read_result != -1, "'read' %s", strerror(errno));
                buf.s[read_result] = 0;
                fprintf(stderr, "%s", buf.s);
                fflush(stderr);
            }
            while(read_result > 0);
        
            ret = close(stderr_pipe.read);
            ASSERT(ret != -1, "'close' %s", strerror(errno));
        
            int wait_status;
            pid_t wpid = waitpid(cpid, &wait_status, 0);
            ASSERT(wpid != -1, "'waitpid' %s", strerror(errno));
            
            compile_error |= wait_status != 0;
        }

        if(compile_error)
        {
            exit_code = EXIT_FAILURE;
            break;
        }

        const String256 program_name_exe = make_str(program_name);

        {
            char cmd[4096] = {};
            char* cmd_cur = cmd;
            char* cmd_end = cmd + sizeof(cmd) - 1;

            {
                const s32 num_written = snprintf(cmd_cur, cmd_end - cmd_cur, "%s ", cur_build->link_cmd);
                ASSERT(num_written >= 0 && num_written < cmd_end - cmd_cur, "cmd overflow.");
                cmd_cur += num_written;
            }

            for(u64 i = 0; i < (u64)cur_build->num_link_flags; i++)
            {
                const s32 num_written = snprintf(cmd_cur, cmd_end - cmd_cur, "%s ", cur_build->link_flags[i]);
                ASSERT(num_written >= 0 && num_written < cmd_end - cmd_cur, "cmd overflow.");
                cmd_cur += num_written;
            }

            for(u64 i = 0; i < (u64)cur_build->num_libs; i++)
            {
                const s32 num_written = snprintf(cmd_cur, cmd_end - cmd_cur, "%s ", cur_build->libs[i]);
                ASSERT(num_written >= 0 && num_written < cmd_end - cmd_cur, "cmd overflow.");
                cmd_cur += num_written;
            }

            {
                const s32 num_written = snprintf(cmd_cur, cmd_end - cmd_cur, "-o %s%s ", inter_dir.s, program_name_exe.s);
                ASSERT(num_written >= 0 && num_written < cmd_end - cmd_cur, "cmd overflow.");
                cmd_cur += num_written;
            }

            for(u64 i = 0; i < num_obj_files; i++)
            {
                const s32 num_written = snprintf(cmd_cur, cmd_end - cmd_cur, "%s ", obj_files[i].s);
                ASSERT(num_written >= 0 && num_written < cmd_end - cmd_cur, "cmd overflow.");
                cmd_cur += num_written;
            }

            printf("Linking...\n");
            run_cmd(cmd);
        }

        {
            make_dirs(deploy_dir);
            String256 src = str_concat_str(inter_dir, program_name_exe);
            String256 dst = str_concat_str(deploy_dir, program_name_exe);
            String256 cmd = MAKE_STRING256("cp ");
            cmd = str_concat_str(cmd, src);
            cmd = str_concat_cstr(cmd, " ");
            cmd = str_concat_str(cmd, dst);
            run_cmd(cmd.s);
        }
    }

    return exit_code;
}
