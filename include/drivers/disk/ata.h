/* VaskentOS v1.7.0 */
#ifndef VASKENTOS_ATA_H
#define VASKENTOS_ATA_H

#include <stdint.h>

#define ATA_PRIMARY_DATA         0x1F0
#define ATA_PRIMARY_ERR          0x1F1
#define ATA_PRIMARY_SECCOUNT     0x1F2
#define ATA_PRIMARY_LBA_LO       0x1F3
#define ATA_PRIMARY_LBA_MID      0x1F4
#define ATA_PRIMARY_LBA_HI       0x1F5
#define ATA_PRIMARY_DRIVE_SEL    0x1F6
#define ATA_PRIMARY_COMMAND      0x1F7
#define ATA_PRIMARY_STATUS       0x1F7

#define ATA_CMD_READ_PIO         0x20
#define ATA_STATUS_BSY           0x80
#define ATA_STATUS_DRQ           0x08
#define ATA_STATUS_ERR           0x01
#define ATA_STATUS_DF            0x20
#define ATA_CMD_WRITE_PIO        0x30
#define ATA_STATUS_DRDY          0x40

void ata_init(void);
int ata_read_sector(uint32_t lba, uint8_t* buffer);
int ata_write_sector(uint32_t lba, const uint8_t* buffer);

#endif /* VASKENTOS_ATA_H */
