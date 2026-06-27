#include <shell/commands.h>
#include <shell/shell.h>
#include <apps/terminal.h>
#include <fs/fat32.h>
#include <libc/string.h>

void cmd_touch(struct shell_command* cmd) {
    if (!cmd || !cmd->argv[1] || cmd->argv[1][0] == '\0') {
        term_write_string("Uso: touch <nombre>\n");
        return;
    }
    const char* filename = cmd->argv[1];
    if (fat32_create_file(filename) == 0) {
        term_write_string("Archivo creado: ");
        term_write_string(filename);
        term_write_string("\n");
    } else {
        term_write_string("Error al crear archivo (disco lleno o nombre inválido)\n");
    }
}