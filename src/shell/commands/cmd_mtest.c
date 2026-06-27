#include <apps/terminal.h>
#include <libc/malloc.h>
#include <shell/shell.h>

void cmd_mtest(struct shell_command* cmd) {
    (void)cmd;
    term_write_string("\nProbando kmalloc (1KB)... ");
    void* ptr = kmalloc(1024);
    if (ptr) {
        term_write_string("OK\n");
        kfree(ptr);
    } else {
        term_write_string("ERROR\n");
    }
}