#ifndef VASKENTOS_COMMANDS_H
#define VASKENTOS_COMMANDS_H

#include <stdint.h>

struct shell_command {
    const char* name;
    int argc;
    const char* argv[16];
};

typedef void (*command_handler_t)(struct shell_command* cmd);

typedef struct {
    const char* name;
    const char* help;
    command_handler_t handler;
} shell_cmd_entry_t;

void shell_execute_command(const char* input);

#endif