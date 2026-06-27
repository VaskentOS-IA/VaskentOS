#include <shell/commands.h>
#include <shell/shell.h>
#include <apps/terminal.h>
#include <fs/fat32.h>
#include <libc/string.h>

void cmd_rm(struct shell_command* cmd) {
    if (!cmd || cmd->argc < 1) {
        term_write_string("Uso: rm <archivo>\n");
        return;
    }
    const char* filename = cmd->argv[0];
    if (fat32_delete_file(filename) == 0) {
        term_write_string("Archivo eliminado: ");
        term_write_string(filename);
        term_write_string("\n");
    } else {
        term_write_string("Error al eliminar archivo\n");
    }
}