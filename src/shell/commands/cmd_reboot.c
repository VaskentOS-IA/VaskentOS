#include <apps/terminal.h>
#include <hal/ports.h>
#include <shell/shell.h>

void cmd_reboot(struct shell_command* cmd) {
    (void)cmd;
    term_write_string("\nReiniciando sistema...");
    while (inb(0x64) & 0x02);
    outb(0x64, 0xFE);
}