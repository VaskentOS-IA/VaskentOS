#include <apps/terminal.h>
#include <kernel/panic.h>
#include <shell/shell.h>

void cmd_panic(struct shell_command* cmd) {
    (void)cmd;
    kpanic("Ejecucion de panic manual");
}