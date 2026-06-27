#include <shell/commands.h>
#include <shell/shell.h>
#include <apps/terminal.h>
#include <fs/fat32.h>
#include <libc/string.h>

static int my_strlen(const char* s) {
    int len = 0;
    while (s[len]) len++;
    return len;
}

static void my_strcat(char* dest, const char* src) {
    while (*dest) dest++;
    while (*src) *dest++ = *src++;
    *dest = '\0';
}

static void to_upper(char* str) {
    while (*str) {
        if (*str >= 'a' && *str <= 'z')
            *str -= 32;
        str++;
    }
}

void cmd_write(struct shell_command* cmd) {
    if (!cmd || cmd->argc < 2) {
        term_write_string("Uso: write <archivo> <texto...>\n");
        return;
    }

    char upper_name[13];
    strcpy(upper_name, cmd->argv[0]);
    to_upper(upper_name);

    char text_buffer[512];
    text_buffer[0] = '\0';
    for (int i = 1; i < cmd->argc; i++) {
        if (i > 1) my_strcat(text_buffer, " ");
        my_strcat(text_buffer, cmd->argv[i]);
    }

    uint32_t len = my_strlen(text_buffer);
    if (len == 0) {
        term_write_string("Texto vacío\n");
        return;
    }

    if (fat32_write_file(upper_name, text_buffer, len) == 0) {
        term_write_string("Archivo escrito: ");
        term_write_string(cmd->argv[0]);  // mostrar nombre original
        term_write_string("\n");
    } else {
        term_write_string("Error al escribir archivo\n");
    }
}