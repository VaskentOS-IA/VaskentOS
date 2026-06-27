#include <apps/terminal.h>
#include <shell/shell.h>

void cmd_version(struct shell_command* cmd) {
    (void)cmd;
    term_write_string("\nVaskentOS v2.0.0 'Aurora'\n");
}