#define FLAG_IMPLEMENTATION
#define FLAG_SHORT
#include "flag.h"

int main(int argc, char **argv) {
    flag_args_t args = {0};

    flag_add(&args,
        "-f", NULL,
        FLAG_STRING, 0,
        "A file"
    );

    flag_add(&args,
        "-n", NULL,
        FLAG_FLOAT, 0,
        "A float"
    );

    flag_add(&args,
        NULL, "--int",
        FLAG_INTEGER, 1,
        "An integer"
    );

    flag_add(&args,
        "-b", NULL,
        FLAG_BOOL, 1,
        "A boolean"
    );

    char **rem = flag_parse(&args, argc, argv);
    if (!rem) {
        flag_help(&args, argc, argv);
        return 69;
    }

    if (*rem) {
        printf("Remaining parameters\n");
        while (*rem) printf("    %s\n", *rem++);
    }

    printf("A file is %s\n", flag_get(&args, "-f")->str);
    printf("A float is %f\n", flag_get(&args, "-n")->f);
    if (flag_get(&args, "--int")->present)
        printf("An integer is %ld\n", flag_get(&args, "--int")->i);

    if (flag_get(&args, "-b")->present)
        printf("A boolean is present\n");
    else
        printf("A boolean is not present\n");

    return 0;
}