/* VaskentOS v2.1.0 - FAT32 structures */
#ifndef VASKENTOS_FAT32_H
#define VASKENTOS_FAT32_H

#include <stdint.h>

/* BPB */
typedef struct {
    uint8_t  jmp[3];
    uint8_t  oem[8];
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t  fat_count;
    uint16_t root_entries;
    uint16_t total_sectors_16;
    uint8_t  media_descriptor;
    uint16_t sectors_per_fat_16;
    uint16_t sectors_per_track;
    uint16_t heads;
    uint32_t hidden_sectors;
    uint32_t total_sectors_32;
    uint32_t sectors_per_fat_32;
    uint16_t flags;
    uint16_t fat_version;
    uint32_t root_cluster;
    uint16_t fs_info_sector;
    uint16_t backup_boot_sector;
    uint8_t  reserved[12];
    uint8_t  drive_number;
    uint8_t  reserved1;
    uint8_t  boot_signature;
    uint32_t volume_id;
    uint8_t  volume_label[11];
    uint8_t  fs_type[8];
    uint8_t  boot_code[420];
    uint16_t signature;
} __attribute__((packed)) fat32_bpb_t;

/* Directorio entry */
typedef struct {
    uint8_t  name[11];
    uint8_t  attributes;
    uint8_t  reserved;
    uint8_t  creation_time_tenth;
    uint16_t creation_time;
    uint16_t creation_date;
    uint16_t last_access_date;
    uint16_t first_cluster_high;
    uint16_t last_mod_time;
    uint16_t last_mod_date;
    uint16_t first_cluster_low;
    uint32_t file_size;
} __attribute__((packed)) fat32_dir_entry_t;

/* Funciones públicas */
void fat32_init(void);
int fat32_mount(void);
uint32_t fat32_cluster_to_sector(uint32_t cluster);
uint32_t fat32_get_root_cluster(void);
uint32_t fat32_get_sectors_per_cluster(void);
uint32_t fat32_next_cluster(uint32_t cluster);
void fat32_read_dir(uint32_t cluster, void (*callback)(fat32_dir_entry_t*));

/* Archivos */
int  fat32_create_file(const char* name);
int  fat32_delete_file(const char* name);   // para rm
int  fat32_write_file(const char* name, const char* data, uint32_t size);
int  fat32_read_file(const char* name, char* buffer, uint32_t max_size);
uint32_t fat32_get_file_size(const char* name);

/* Directorios y navegación */
uint32_t fat32_get_current_dir(void);
int fat32_set_current_dir(uint32_t cluster);
int fat32_change_dir(const char* name);
int fat32_create_directory(const char* name);
int fat32_remove_directory(const char* name);

#endif