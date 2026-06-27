#include <apps/terminal.h>
#include <shell/shell.h>
void cmd_about(struct shell_command* cmd) {
    (void)cmd;
    term_write_string("\nVaskentOS: sistema operativo educativo x86 32-bit.\n");
    term_write_string("Kernel grafico, shell modular, mouse PS/2 y ATA PIO.\n");
}