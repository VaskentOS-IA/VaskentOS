#include <apps/terminal.h>
#include <shell/commands.h>
#include <shell/shell.h>

void cmd_help(struct shell_command* cmd) {
    (void)cmd;
    term_write_string("\nComandos disponibles:\n");
    term_write_string("  help, clear, cls, version, about, reboot\n");
    term_write_string("  panic, mem, uptime, mtest, dread\n");
    term_write_string("  ls, cat, touch, write, rm\n");
    term_write_string("  cd, mkdir, rmdir\n");
}