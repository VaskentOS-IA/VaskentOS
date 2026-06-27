#include <apps/terminal.h>
#include <shell/shell.h>

void cmd_clear(struct shell_command* cmd) {
    (void)cmd;
    term_clear();
}