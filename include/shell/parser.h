/* VaskentOS v1.7.0 */
#ifndef VASKENTOS_SHELL_PARSER_H
#define VASKENTOS_SHELL_PARSER_H

#include <stdint.h>

#define SHELL_MAX_ARGUMENTS 8

struct shell_command {
    char* name;
    uint32_t argc;
    char* argv[SHELL_MAX_ARGUMENTS];
};

int shell_parse_command(char* input, struct shell_command* command);

#endif
