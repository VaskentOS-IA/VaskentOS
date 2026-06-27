#include <shell/commands.h>
#include <apps/terminal.h>
#include <fs/fat32.h>
#include <libc/string.h>
#include <shell/shell.h>

void cmd_cd(struct shell_command* cmd) {
    if (!cmd || cmd->argc < 1) {
        term_write_string("Uso: cd <directorio>\n");
        term_write_string("  cd ..   : subir al directorio padre\n");
        term_write_string("  cd /    : ir a la raíz\n");
        return;
    }
    const char* path = cmd->argv[0];
    if (fat32_change_dir(path) == 0) {

    } else {
        term_write_string("No se puede cambiar al directorio: ");
        term_write_string(path);
        term_write_string("\n");
    }
}