/* VaskentOS v1.7.0 */
#include <shell/parser.h>

static int is_space(char c) {
    return c == ' ' || c == '\t';
}

static char* skip_spaces(char* text) {

    while (*text != '\0' && is_space(*text)) {
        text++;
    }

    return text;
}

static void trim_right(char* text) {

    uint32_t length = 0;

    while (text[length] != '\0') {
        length++;
    }

    while (length > 0 && is_space(text[length - 1])) {
        text[length - 1] = '\0';
        length--;
    }
}

int shell_parse_command(char* input, struct shell_command* command) {

    if (input == 0 || command == 0) {
        return 0;
    }

    command->name = 0;
    command->argc = 0;

    for (uint32_t i = 0; i < SHELL_MAX_ARGUMENTS; i++) {
        command->argv[i] = 0;
    }

    input = skip_spaces(input);
    trim_right(input);

    if (*input == '\0') {
        return 0;
    }

    command->name = input;

    while (*input != '\0' && !is_space(*input)) {
        input++;
    }

    while (*input != '\0') {
        *input = '\0';
        input++;
        input = skip_spaces(input);

        if (*input == '\0') {
            break;
        }

        if (command->argc < SHELL_MAX_ARGUMENTS) {
            command->argv[command->argc] = input;
            command->argc++;
        }

        while (*input != '\0' && !is_space(*input)) {
            input++;
        }
    }

    return 1;
}
