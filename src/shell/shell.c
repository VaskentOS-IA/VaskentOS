#include <apps/terminal.h>
#include <shell/commands.h>
#include <libc/string.h>

#define SHELL_MAX_INPUT 256
static char input_buffer[SHELL_MAX_INPUT];
static uint32_t input_len = 0;

void shell_initialize(void) {
    term_write_string("SISTEMA OPERATIVO INICIADO\n");
    term_write_string("VShell> ");
}

void shell_handle_character(char c) {
    if (c == '\n') {
        term_write_char('\n');
        if (input_len > 0) {
            input_buffer[input_len] = '\0';
            shell_execute_command(input_buffer);
            input_len = 0;
        }
        term_write_string("VShell> ");
        return;
    }
    if (c == '\b') {
        if (input_len > 0) {
            input_len--;
            term_write_char('\b');
        }
        return;
    }
    if (input_len < SHELL_MAX_INPUT - 1) {
        input_buffer[input_len++] = c;
        term_write_char(c);
    }
}