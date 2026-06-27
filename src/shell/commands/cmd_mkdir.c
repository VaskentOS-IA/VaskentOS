#include <shell/commands.h>
#include <shell/shell.h>
#include <apps/terminal.h>
#include <fs/fat32.h>
#include <libc/string.h>

void cmd_mkdir(struct shell_command* cmd) {
    if (!cmd || cmd->argc < 1) {
        term_write_string("Uso: mkdir <nombre>\n");
        return;
    }
    const char* name = cmd->argv[0];
    if (fat32_create_directory(name) == 0) {
        term_write_string("Directorio creado: ");
        term_write_string(name);
        term_write_string("\n");
    } else {
        term_write_string("Error al crear directorio\n");
    }
}