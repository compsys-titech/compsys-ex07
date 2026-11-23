#include "checks.h"
#include <string.h>

int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "error") && !strcmp(argv[2], "fetch"))
        return fetch_error(argv[3]);
    if (argc != 2) return 2;
    const char *name = argv[1];
    begin_group(name);
    if (!strcmp(name, "parts")) test_parts();
    else if (!strcmp(name, "control")) test_control();
    else if (!strcmp(name, "processor")) test_processor();
    else if (!strcmp(name, "student")) student_cases();
    else if (!strcmp(name, "example-fetch")) observe_fetch();
    else if (!strcmp(name, "example-decode")) observe_decode();
    else if (!strcmp(name, "example-step")) observe_step();
    else if (!strcmp(name, "example-run")) observe_run();
    else return 2;
    return finish_group();
}
