#include <apps/terminal.h>
#include <shell/shell.h>
#include <cpu/timer.h>
#include <libc/string.h>

void cmd_uptime(struct shell_command* cmd) {
    (void)cmd;
    char buf[32];
    uint32_t sec = timer_get_ticks() / 100;
    term_write_string("\nUptime: ");
    itoa(sec, buf, 10);
    term_write_string(buf);
    term_write_string(" segundos.\n");
}