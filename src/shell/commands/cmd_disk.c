#include <apps/terminal.h>
#include <drivers/disk/ata.h>
#include <libc/string.h>
#include <shell/shell.h>

void cmd_dread(struct shell_command* cmd) {
    (void)cmd;
    uint8_t sector[512];
    char hex[16];
    term_write_string("\n[DISK] Leyendo sector 0...\n");
    if (!ata_read_sector(0, sector)) {
        term_write_string("[DISK] No se pudo leer el disco ATA.\n");
        return;
    }
    term_write_string("Bytes: ");
    for (uint32_t i = 0; i < 8; i++) {
        itoa(sector[i], hex, 16);
        term_write_string(hex);
        term_write_string(" ");
    }
    term_write_string("\n");
}