/* flag.h
 * v0.1
 * public domain argument parser
 * https://github.com/Noderyos/flag
 * no warranty implied; use at your own risk

USAGE

    Do this:
        #define FLAG_IMPLEMENTATION
    before you include this file in *one* C or C++ file to create the implementation.

    // i.e. it should look like this:
    #include ...
    #include ...
    #include ...
    #define FLAG_IMPLEMENTATION
    #include "flag.h"

DOCUMENTATION

    You shall not use any symbols prefixed with ‘_’,
    unless you know exactly what you're doing.

    List of supplied symbols
        * enum flag_type
            - Argument type, used for parsing

        * struct flag_arg
            - Argument element, includes all types using union,
                ._type field indicates which field below is used
                    FLAG_INTEGER  > .i       - long
                    FLAG_FLOAT   > .f        - float
                    FLAG_BOOL    > .present  - int
                    FLAG_STRING  > .str      - char*

        * void flag_add(
              struct flag_args *args,
              const char *sname, const char *lname,
              enum flag_type t,
              int optional,
              const char* desc);
            - Add argument, sname stands for short name, lname for long name.

        * char **flag_parse(struct flag_args *args, int argc, char **argv);
            - Parse program arguments into args.
            - Returns pointer to remaining parameters.

        * struct flag_arg *flag_get(struct flag_args *args, const char *name);
            - Helper function to get a pointer to requested argument.
            - name can be long or short name.

        * void flag_help(struct flag_args *args, int argc, char **argv);
            - Display help page for configured arguments.

        * void flag_free(struct flag_args *args);
            - Free arguments.

    Short mode
        Do this:
            #define FLAG_SHORT
        before you include this file

        Added enums
            * FLAG_INTEGER  > FLAG_INT
            * FLAG_STRING  > FLAG_STR

        Added typedefs
            * enum flag_type > flag_type_t
            * struct flag_arg > flag_arg_t
            * struct flag_args > flag_args_t

LICENSE

    See end of file for license information.
*/

#ifndef FLAG_H
#define FLAG_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum flag_type {
    FLAG_INTEGER,
    FLAG_FLOAT,
    FLAG_BOOL,
    FLAG_STRING,
#ifdef FLAG_SHORT
    FLAG_INT = FLAG_INTEGER,
    FLAG_STR = FLAG_STRING,
#endif
};

struct flag_arg {
    enum flag_type _type;
    const char *_sname;
    const char *_lname;
    const char *_desc;

    int _optional;
    int present; // used as value for booleans

    // value
    union {
        long i;
        float f;
        char *str;
    };
} ;

struct flag_args {
    struct flag_arg *items;
    size_t cap;
    size_t len;
};

void flag_add(
    struct flag_args *args,
    const char *sname, const char *lname,
    enum flag_type t,
    int optional,
    const char* desc
);

char **flag_parse(struct flag_args *args, int argc, char **argv);
struct flag_arg *flag_get(struct flag_args *args, const char *name);
void flag_help(struct flag_args *args, int argc, char **argv);
void flag_free(struct flag_args *args);

#ifdef FLAG_SHORT
#undef FLAG_SHORT

typedef enum flag_type flag_type_t;
typedef struct flag_arg flag_arg_t;
typedef struct flag_args flag_args_t;

#endif

#endif
#ifdef FLAG_IMPLEMENTATION
#undef FLAG_IMPLEMENTATION

#include <assert.h>
#include <stdlib.h>

#define _flag_da_reserve(da, expected_capacity) \
    do { \
        if ((expected_capacity) > (da)->cap) { \
            if ((da)->cap == 0) { \
                (da)->cap = 2; \
            } \
            while ((expected_capacity) > (da)->cap) { \
                (da)->cap *= 2; \
            } \
            (da)->items = realloc((da)->items, \
                                  (da)->cap * sizeof(*(da)->items)); \
            assert((da)->items != NULL && "Buy more RAM lol"); \
        } \
    } while (0)

#define _flag_da_append(da, item) \
    do { \
        _flag_da_reserve((da), (da)->len + 1); \
        (da)->items[(da)->len++] = (item); \
    } while (0)

#define _flag_da_foreach(type, it, da) \
    for (type *it = (da)->items; it < (da)->items + (da)->len; ++it)

#define _flag_shift(argc, argv) (argc--, *(++argv))

void flag_add(
    struct flag_args *args,
    const char *sname, const char *lname,
    enum flag_type t,
    int optional,
    const char* desc
) {
    _flag_da_append(args, ((struct flag_arg){
        ._type = t,
        ._sname = sname,
        ._lname = lname,
        ._desc = desc,
        ._optional = optional,
        .present = 0
    }));
}

char **flag_parse(struct flag_args *args, int argc, char **argv) {
    argc--;
    while (_flag_shift(argc, argv)) {
        if (strcmp(*argv, "-h") == 0 || strcmp(*argv, "--help") == 0)
            return NULL;

        struct flag_arg *arg = NULL;
        for (int i = 0; i < (int)args->len; ++i) {
            struct flag_arg a = args->items[i];
            if ((a._sname && strcmp(*argv, a._sname) == 0) ||
                  (a._lname && strcmp(*argv, a._lname) == 0)) {
                arg = &args->items[i];
                break;
            }
        }
        if (!arg) break;

        if (argc == 0 && arg->_type != FLAG_BOOL) {
            fprintf(stderr, "Missing value for option `");
            if (arg->_sname) {
                fprintf(stderr, "%s", arg->_sname);
                if (arg->_lname) fprintf(stderr, "/");
            }
            if (arg->_lname) fprintf(stderr, "%s", arg->_lname);
            fprintf(stderr, "`\n");
            return NULL;
        }
        arg->present = 1;

        if (arg->_type != FLAG_BOOL) {
            char *v = _flag_shift(argc, argv);
            switch (arg->_type) {
            case FLAG_INTEGER: {
                char *endp;
                arg->i = strtol(v, &endp, 10);
                if (*endp) {
                    fprintf(stderr, "Invalid value for option `");
                    if (arg->_sname) {
                        fprintf(stderr, "%s", arg->_sname);
                        if (arg->_lname) fprintf(stderr, "/");
                    }
                    if (arg->_lname) fprintf(stderr, "%s", arg->_lname);
                    fprintf(stderr, "`\n");
                    return NULL;
                }
            } break;
            case FLAG_FLOAT: {
                char *endp;
                arg->f = strtof(v, &endp);
                if (*endp) {
                    fprintf(stderr, "Invalid value for option `");
                    if (arg->_sname) {
                        fprintf(stderr, "%s", arg->_sname);
                        if (arg->_lname) fprintf(stderr, "/");
                    }
                    if (arg->_lname) fprintf(stderr, "%s", arg->_lname);
                    fprintf(stderr, "`\n");
                    return NULL;
                }
            } break;
            case FLAG_BOOL: break;
            case FLAG_STRING: arg->str = v; break;
            }
        }
    }
    _flag_da_foreach(struct flag_arg, arg, args) {
        if (!arg->_optional && !arg->present) {
            fprintf(stderr, "Missing parameter `");
            if (arg->_sname) {
                fprintf(stderr, "%s", arg->_sname);
                if (arg->_lname) fprintf(stderr, "/");
            }
            if (arg->_lname) fprintf(stderr, "%s", arg->_lname);
            fprintf(stderr, "`\n");
            return NULL;
        }
    }
    return argv;
}

struct flag_arg *flag_get(struct flag_args *args, const char *name) {
    for (int i = 0; i < (int)args->len; ++i) {
        struct flag_arg a = args->items[i];
        if ((a._sname && strcmp(name, a._sname) == 0) ||
                  (a._lname && strcmp(name, a._lname) == 0)) {
            return &args->items[i];
        }
    }
    return NULL;
}

void flag_help(struct flag_args *args, int argc, char **argv) {
    (void)argc;
    fprintf(stderr, "Usage: %s [OPTION]...\n", *argv);

    int max_len = 10; // "-h, --help"
    _flag_da_foreach(struct flag_arg, arg, args) {
        size_t len = 0;
        if (arg->_sname) {
            len += strlen(arg->_sname);
            if (arg->_lname) len += 2;
        }
        if (arg->_lname) len += strlen(arg->_lname);
        if ((int)len > max_len) max_len = (int)len;
    }

    char tmp[1024];

    _flag_da_foreach(struct flag_arg, arg, args) {
        char *s = tmp;
        if (arg->_sname) {
            s += sprintf(s, "%s", arg->_sname);
            if (arg->_lname) s += sprintf(s, ", ");
        }
        if (arg->_lname) sprintf(s, "%s", arg->_lname);

        fprintf(stderr, "    %c %-*s  %s\n",
            (arg->_optional) ? ' ' : '*',
            max_len, tmp, arg->_desc);
    }
    fprintf(stderr, "      %-*s  Show this help message\n",
        max_len, "-h, --help");
}

void flag_free(struct flag_args *args) {
    free(args->items);
    args->cap = 0;
    args->len = 0;
}

#endif

/*
------------------------------------------------------------------------------
This is free and unencumbered software released into the public domain.
Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
software, either in source code form or as a compiled binary, for any purpose,
commercial or non-commercial, and by any means.
In jurisdictions that recognize copyright laws, the author or authors of this
software dedicate any and all copyright interest in the software to the public
domain. We make this dedication for the benefit of the public at large and to
the detriment of our heirs and successors. We intend this dedication to be an
overt act of relinquishment in perpetuity of all present and future rights to
this software under copyright law.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
------------------------------------------------------------------------------
*/