#include <apps/terminal.h>
#include <libc/string.h>
#include <memory/pmm.h>
#include <shell/shell.h>

void cmd_mem(struct shell_command* cmd) {
    (void)cmd;
    char buf[32];
    uint32_t total = pmm_get_total_memory() / 1024 / 1024;
    uint32_t used = pmm_get_used_memory() / 1024 / 1024;
    uint32_t free = pmm_get_free_memory() / 1024 / 1024;

    term_write_string("\nRAM Total: ");
    itoa(total, buf, 10);
    term_write_string(buf);
    term_write_string(" MB | Usada: ");
    itoa(used, buf, 10);
    term_write_string(buf);
    term_write_string(" MB | Libre: ");
    itoa(free, buf, 10);
    term_write_string(buf);
    term_write_string(" MB\n");
}