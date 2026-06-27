#include <shell/commands.h>
#include <apps/terminal.h>
#include <fs/fat32.h>
#include <libc/malloc.h>
#include <libc/string.h>
#include <shell/shell.h>

void cmd_cat(struct shell_command* cmd) {
    if (!cmd || !cmd->argv[1]) {
        term_write_string("Uso: cat <archivo>\n");
        return;
    }
    const char* filename = cmd->argv[1];
    uint32_t file_size = fat32_get_file_size(filename);
    if (file_size == 0) {
        term_write_string("Archivo no encontrado o vacío\n");
        return;
    }
    char* buffer = kmalloc(file_size + 1);
    if (!buffer) {
        term_write_string("Error de memoria\n");
        return;
    }
    int bytes = fat32_read_file(filename, buffer, file_size);
    if (bytes < 0) {
        term_write_string("Error al leer archivo\n");
        kfree(buffer);
        return;
    }
    buffer[bytes] = '\0';
    term_write_string("\n");
    term_write_string(buffer);
    term_write_string("\n");
    kfree(buffer);
}