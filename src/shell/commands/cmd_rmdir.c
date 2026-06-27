#include <shell/commands.h>
#include <shell/shell.h>
#include <apps/terminal.h>
#include <fs/fat32.h>
#include <libc/string.h>

void cmd_rmdir(struct shell_command* cmd) {
    if (!cmd || cmd->argc < 1) {
        term_write_string("Uso: rmdir <directorio>\n");
        return;
    }
    const char* name = cmd->argv[0];
    if (fat32_remove_directory(name) == 0) {
        term_write_string("Directorio eliminado: ");
        term_write_string(name);
        term_write_string("\n");
    } else {
        term_write_string("Error al eliminar directorio (debe estar vacío)\n");
    }
}