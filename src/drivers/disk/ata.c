/* VaskentOS v2.0.0 - ATA driver con lectura y escritura */
#include <drivers/disk/ata.h>
#include <hal/ports.h>

#define ATA_TIMEOUT 1000000

void ata_init(void) {
    outb(ATA_PRIMARY_DRIVE_SEL, 0xA0);
    for (uint32_t i = 0; i < 10000; i++) {
        (void)inb(ATA_PRIMARY_STATUS);
    }
}

static int ata_wait_not_busy(void) {
    for (uint32_t timeout = ATA_TIMEOUT; timeout > 0; timeout--) {
        uint8_t status = inb(ATA_PRIMARY_STATUS);
        if ((status & ATA_STATUS_BSY) == 0) {
            return (status & (ATA_STATUS_ERR | ATA_STATUS_DF)) == 0;
        }
    }
    return 0;
}

static int ata_wait_drq(void) {
    for (uint32_t timeout = ATA_TIMEOUT; timeout > 0; timeout--) {
        uint8_t status = inb(ATA_PRIMARY_STATUS);
        if (status & (ATA_STATUS_ERR | ATA_STATUS_DF)) {
            return 0;
        }
        if ((status & ATA_STATUS_BSY) == 0 && (status & ATA_STATUS_DRQ)) {
            return 1;
        }
    }
    return 0;
}

static int ata_wait_ready(void) {
    for (uint32_t timeout = ATA_TIMEOUT; timeout > 0; timeout--) {
        uint8_t status = inb(ATA_PRIMARY_STATUS);
        if (status & (ATA_STATUS_ERR | ATA_STATUS_DF)) return 0;
        if ((status & ATA_STATUS_BSY) == 0 && (status & ATA_STATUS_DRDY)) return 1;
    }
    return 0;
}

int ata_read_sector(uint32_t lba, uint8_t* buffer) {
    if (!buffer) return 0;
    if (!ata_wait_not_busy()) return 0;

    outb(ATA_PRIMARY_DRIVE_SEL, (uint8_t)(0xE0 | ((lba >> 24) & 0x0F)));
    outb(ATA_PRIMARY_SECCOUNT, 1);
    outb(ATA_PRIMARY_LBA_LO, (uint8_t)lba);
    outb(ATA_PRIMARY_LBA_MID, (uint8_t)(lba >> 8));
    outb(ATA_PRIMARY_LBA_HI, (uint8_t)(lba >> 16));
    outb(ATA_PRIMARY_COMMAND, ATA_CMD_READ_PIO);

    if (!ata_wait_drq()) return 0;

    uint16_t* ptr = (uint16_t*)buffer;
    for (uint32_t i = 0; i < 256; i++) {
        ptr[i] = inw(ATA_PRIMARY_DATA);
    }
    return 1;
}

int ata_write_sector(uint32_t lba, const uint8_t* buffer) {
    if (!buffer) return 0;
    if (!ata_wait_ready()) return 0;

    outb(ATA_PRIMARY_DRIVE_SEL, (uint8_t)(0xE0 | ((lba >> 24) & 0x0F)));
    outb(ATA_PRIMARY_SECCOUNT, 1);
    outb(ATA_PRIMARY_LBA_LO, (uint8_t)lba);
    outb(ATA_PRIMARY_LBA_MID, (uint8_t)(lba >> 8));
    outb(ATA_PRIMARY_LBA_HI, (uint8_t)(lba >> 16));
    outb(ATA_PRIMARY_COMMAND, ATA_CMD_WRITE_PIO);

    if (!ata_wait_ready()) return 0;

    const uint16_t* ptr = (const uint16_t*)buffer;
    for (uint32_t i = 0; i < 256; i++) {
        outw(ATA_PRIMARY_DATA, ptr[i]);
    }

    // Esperar a que termine la escritura
    return ata_wait_ready();
}