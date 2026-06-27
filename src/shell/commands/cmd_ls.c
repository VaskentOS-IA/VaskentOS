#include <shell/shell.h>
#include <shell/commands.h>
#include <apps/terminal.h>
#include <fs/fat32.h>
#include <libc/string.h>

static void print_entry(fat32_dir_entry_t* entry) {
    char name[13];
    memcpy(name, entry->name, 8);
    name[8] = '\0';
    for (int i = 7; i >= 0 && name[i] == ' '; i--) name[i] = '\0';
    if (entry->name[8] != ' ') {
        name[8] = '.';
        memcpy(name + 9, entry->name + 8, 3);
        name[12] = '\0';
    }
    term_write_string("  ");
    term_write_string(name);
    if (entry->attributes & 0x10) term_write_string("/");
    term_write_string("\n");
}

void cmd_ls(struct shell_command* cmd) {
    (void)cmd;
    term_write_string("\nArchivos en la raíz:\n");
    fat32_read_dir(fat32_get_root_cluster(), print_entry);
}