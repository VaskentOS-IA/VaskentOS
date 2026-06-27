/* VaskentOS v2.1.0 - FAT32 driver completo (archivos y directorios) */
#include <fs/fat32.h>
#include <drivers/disk/ata.h>
#include <drivers/serial/serial.h>
#include <libc/string.h>

typedef struct {
    uint32_t first_data_sector;
    uint32_t root_cluster;
    uint32_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint32_t fat_start;
    uint32_t data_start;
} fat32_fs_t;

static fat32_fs_t fs;
static uint32_t volume_start_lba = 0;
static uint32_t current_dir_cluster = 0;    // directorio actual (0 = raíz)

/* -------------------- Internas -------------------- */
static uint32_t fat32_next_cluster_internal(uint32_t cluster) {
    uint32_t fat_offset = cluster * 4;
    uint32_t fat_sector = fs.fat_start + (fat_offset / 512);
    uint32_t offset_in_sector = fat_offset % 512;
    uint8_t sector[512];
    if (!ata_read_sector(fat_sector, sector)) return 0x0FFFFFF8;
    uint32_t next = *(uint32_t*)(sector + offset_in_sector);
    return next & 0x0FFFFFFF;
}

static void format_name(char* out, const uint8_t* name) {
    int i;
    for (i = 0; i < 8 && name[i] != ' '; i++) out[i] = name[i];
    out[i] = '\0';
    if (name[8] != ' ') {
        out[i] = '.';
        for (int j = 0; j < 3; j++) out[i+1+j] = name[8+j];
        out[i+4] = '\0';
    }
}

static uint32_t find_free_cluster(void) {
    uint8_t sector[512];
    uint32_t fat_sectors = (fs.data_start - fs.fat_start);
    for (uint32_t sec = 0; sec < fat_sectors; sec++) {
        if (!ata_read_sector(fs.fat_start + sec, sector)) break;
        for (uint32_t offset = 0; offset < 512; offset += 4) {
            uint32_t val = *(uint32_t*)(sector + offset) & 0x0FFFFFFF;
            if (val == 0) {
                uint32_t cluster = sec * (512/4) + offset/4 + 2;
                return cluster;
            }
        }
    }
    return 0;
}

static int mark_cluster_used(uint32_t cluster) {
    uint32_t fat_offset = cluster * 4;
    uint32_t fat_sector = fs.fat_start + (fat_offset / 512);
    uint32_t offset_in_sector = fat_offset % 512;
    uint8_t sector[512];
    if (!ata_read_sector(fat_sector, sector)) return 0;
    *(uint32_t*)(sector + offset_in_sector) = 0x0FFFFFF8;
    return ata_write_sector(fat_sector, sector);
}

static int set_next_cluster(uint32_t cluster, uint32_t next_cluster) {
    uint32_t fat_offset = cluster * 4;
    uint32_t fat_sector = fs.fat_start + (fat_offset / 512);
    uint32_t offset_in_sector = fat_offset % 512;
    uint8_t sector[512];
    if (!ata_read_sector(fat_sector, sector)) return 0;
    *(uint32_t*)(sector + offset_in_sector) = next_cluster;
    return ata_write_sector(fat_sector, sector);
}

static int write_cluster(uint32_t cluster, const uint8_t* data, uint32_t size) {
    uint32_t sector = fs.data_start + (cluster - 2) * fs.sectors_per_cluster;
    uint8_t buffer[512];
    memset(buffer, 0, 512);
    memcpy(buffer, data, size < 512 ? size : 512);
    return ata_write_sector(sector, buffer);
}

static int read_cluster(uint32_t cluster, uint8_t* buffer) {
    uint32_t sector = fs.data_start + (cluster - 2) * fs.sectors_per_cluster;
    return ata_read_sector(sector, buffer);
}

/* -------------------- API pública -------------------- */
uint32_t fat32_next_cluster(uint32_t cluster) {
    return fat32_next_cluster_internal(cluster);
}

uint32_t fat32_get_sectors_per_cluster(void) { return fs.sectors_per_cluster; }

void fat32_init(void) {
    if (fat32_mount() == 0) serial_write_string("[FAT32] OK\n");
    else serial_write_string("[FAT32] Falló\n");
}

int fat32_mount(void) {
    uint8_t sector[512];
    if (!ata_read_sector(0, sector)) return -1;
    if (sector[510] != 0x55 || sector[511] != 0xAA) return -1;

    uint8_t part_type = sector[0x1C2];
    uint32_t lba_start = *(uint32_t*)(sector + 0x1C6);
    if (part_type != 0x0C && part_type != 0x0B) {
        lba_start = 0;
        if (!ata_read_sector(0, sector)) return -1;
        if (sector[510] != 0x55 || sector[511] != 0xAA) return -1;
    } else {
        if (!ata_read_sector(lba_start, sector)) return -1;
    }

    fat32_bpb_t* bpb = (fat32_bpb_t*)sector;
    if (bpb->sectors_per_fat_32 == 0) return -1;

    fs.bytes_per_sector = bpb->bytes_per_sector;
    fs.sectors_per_cluster = bpb->sectors_per_cluster;
    fs.root_cluster = bpb->root_cluster;

    uint32_t reserved_sectors = bpb->reserved_sectors;
    uint32_t sectors_per_fat = bpb->sectors_per_fat_32;
    fs.fat_start = lba_start + reserved_sectors;
    fs.data_start = fs.fat_start + (bpb->fat_count * sectors_per_fat);
    volume_start_lba = lba_start;

    current_dir_cluster = fs.root_cluster;   // directorio actual = raíz

    serial_write_string("[FAT32] Montado. Cluster raíz: ");
    char buf[16];
    itoa(fs.root_cluster, buf, 10);
    serial_write_string(buf);
    serial_write_string("\n");
    return 0;
}

uint32_t fat32_cluster_to_sector(uint32_t cluster) {
    return fs.data_start + (cluster - 2) * fs.sectors_per_cluster;
}

uint32_t fat32_get_root_cluster(void) { return fs.root_cluster; }

void fat32_read_dir(uint32_t cluster, void (*callback)(fat32_dir_entry_t*)) {
    uint32_t current = cluster;
    while (current < 0x0FFFFFF8) {
        uint32_t sector = fat32_cluster_to_sector(current);
        uint8_t buffer[512];
        for (uint32_t i = 0; i < fs.sectors_per_cluster; i++) {
            if (!ata_read_sector(sector + i, buffer)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* entry = (fat32_dir_entry_t*)(buffer + offset);
                if (entry->name[0] == 0x00) return;
                if (entry->name[0] == 0xE5) continue;
                if (entry->attributes & 0x0F) continue;
                if (callback) callback(entry);
            }
        }
        current = fat32_next_cluster_internal(current);
    }
}

/* -------------------- Archivos -------------------- */
int fat32_create_file(const char* name) {
    if (!name || strlen(name) > 11) return -1;

    uint32_t dir = current_dir_cluster;
    uint8_t dir_buf[512];
    int found = 0;
    uint32_t target_sector = 0, target_offset = 0;
    while (dir < 0x0FFFFFF8 && !found) {
        uint32_t sector = fat32_cluster_to_sector(dir);
        for (uint32_t i = 0; i < fs.sectors_per_cluster && !found; i++) {
            if (!ata_read_sector(sector + i, dir_buf)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* e = (fat32_dir_entry_t*)(dir_buf + offset);
                if (e->name[0] == 0x00 || e->name[0] == 0xE5) {
                    target_sector = sector + i;
                    target_offset = offset;
                    found = 1;
                    break;
                }
            }
        }
        if (!found) dir = fat32_next_cluster_internal(dir);
    }
    if (!found) return -1;

    fat32_dir_entry_t* entry = (fat32_dir_entry_t*)(dir_buf + target_offset);
    memset(entry, 0, 32);
    int i;
    for (i = 0; i < 8 && name[i] && name[i] != '.'; i++) entry->name[i] = name[i];
    for (; i < 8; i++) entry->name[i] = ' ';
    if (name[i] == '.') {
        i++;
        for (int j = 0; j < 3 && name[i + j]; j++) entry->name[8 + j] = name[i + j];
    } else {
        for (int j = 0; j < 3; j++) entry->name[8 + j] = ' ';
    }
    entry->attributes = 0x20;
    entry->first_cluster_low = 0;
    entry->first_cluster_high = 0;
    entry->file_size = 0;

    if (!ata_write_sector(target_sector, dir_buf)) return -1;
    serial_write_string("[FAT32] Archivo creado: ");
    serial_write_string(name);
    serial_write_string("\n");
    return 0;
}

int fat32_delete_file(const char* name) {
    if (!name) return -1;

    uint32_t dir = current_dir_cluster;
    uint8_t dir_buf[512];
    int found = 0;
    uint32_t target_sector = 0, target_offset = 0;
    while (dir < 0x0FFFFFF8 && !found) {
        uint32_t sector = fat32_cluster_to_sector(dir);
        for (uint32_t i = 0; i < fs.sectors_per_cluster && !found; i++) {
            if (!ata_read_sector(sector + i, dir_buf)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* e = (fat32_dir_entry_t*)(dir_buf + offset);
                if (e->name[0] == 0x00) goto next_dir;
                if (e->name[0] == 0xE5) continue;
                char entry_name[13];
                format_name(entry_name, e->name);
                if (strcmp(entry_name, name) == 0) {
                    target_sector = sector + i;
                    target_offset = offset;
                    found = 1;
                    break;
                }
            }
        }
        if (!found) {
            next_dir:
            dir = fat32_next_cluster_internal(dir);
        }
    }
    if (!found) return -1;

    fat32_dir_entry_t* entry = (fat32_dir_entry_t*)(dir_buf + target_offset);
    entry->name[0] = 0xE5;
    if (!ata_write_sector(target_sector, dir_buf)) return -1;

    // Liberar los clusters del archivo (recorrer FAT y marcar como libres)
    uint32_t first_cluster = (entry->first_cluster_high << 16) | entry->first_cluster_low;
    if (first_cluster != 0) {
        uint32_t current = first_cluster;
        while (current < 0x0FFFFFF8) {
            uint32_t next = fat32_next_cluster_internal(current);
            uint32_t fat_offset = current * 4;
            uint32_t fat_sector = fs.fat_start + (fat_offset / 512);
            uint32_t offset_in_sector = fat_offset % 512;
            uint8_t fat_buf[512];
            if (!ata_read_sector(fat_sector, fat_buf)) break;
            *(uint32_t*)(fat_buf + offset_in_sector) = 0;
            ata_write_sector(fat_sector, fat_buf);
            current = next;
        }
    }

    serial_write_string("[FAT32] Archivo eliminado: ");
    serial_write_string(name);
    serial_write_string("\n");
    return 0;
}

uint32_t fat32_get_file_size(const char* name) {
    uint32_t dir = current_dir_cluster;
    uint8_t buffer[512];
    while (dir < 0x0FFFFFF8) {
        uint32_t sector = fat32_cluster_to_sector(dir);
        for (uint32_t i = 0; i < fs.sectors_per_cluster; i++) {
            if (!ata_read_sector(sector + i, buffer)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* entry = (fat32_dir_entry_t*)(buffer + offset);
                if (entry->name[0] == 0x00) goto next_dir;
                if (entry->name[0] == 0xE5) continue;
                char entry_name[13];
                format_name(entry_name, entry->name);
                if (strcmp(entry_name, name) == 0) {
                    return entry->file_size;
                }
            }
        }
        next_dir:
        dir = fat32_next_cluster_internal(dir);
    }
    return 0;
}

int fat32_read_file(const char* name, char* out_buf, uint32_t max_size) {
    if (!name || !out_buf) return -1;
    uint32_t dir = current_dir_cluster;
    uint8_t buffer[512];
    uint32_t file_cluster = 0;
    uint32_t file_size = 0;
    while (dir < 0x0FFFFFF8) {
        uint32_t sector = fat32_cluster_to_sector(dir);
        for (uint32_t i = 0; i < fs.sectors_per_cluster; i++) {
            if (!ata_read_sector(sector + i, buffer)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* entry = (fat32_dir_entry_t*)(buffer + offset);
                if (entry->name[0] == 0x00) goto next_dir;
                if (entry->name[0] == 0xE5) continue;
                char entry_name[13];
                format_name(entry_name, entry->name);
                if (strcmp(entry_name, name) == 0) {
                    file_cluster = (entry->first_cluster_high << 16) | entry->first_cluster_low;
                    file_size = entry->file_size;
                    break;
                }
            }
            if (file_cluster) break;
        }
        if (file_cluster) break;
        next_dir:
        dir = fat32_next_cluster_internal(dir);
    }
    if (file_cluster == 0) return -1;

    uint32_t to_read = (file_size < max_size) ? file_size : max_size;
    uint32_t bytes_read = 0;
    uint32_t current = file_cluster;
    uint8_t temp[512];
    while (current < 0x0FFFFFF8 && bytes_read < to_read) {
        if (!read_cluster(current, temp)) return -1;
        uint32_t chunk = (to_read - bytes_read < 512) ? (to_read - bytes_read) : 512;
        memcpy(out_buf + bytes_read, temp, chunk);
        bytes_read += chunk;
        current = fat32_next_cluster_internal(current);
    }
    return bytes_read;
}

int fat32_write_file(const char* name, const char* data, uint32_t size) {
    if (!name || !data) return -1;
    if (size == 0) return 0;

    uint32_t dir = current_dir_cluster;
    uint8_t dir_buf[512];
    int found = 0;
    uint32_t entry_sector = 0;
    fat32_dir_entry_t* entry = NULL;
    while (dir < 0x0FFFFFF8 && !found) {
        uint32_t sector = fat32_cluster_to_sector(dir);
        for (uint32_t i = 0; i < fs.sectors_per_cluster && !found; i++) {
            if (!ata_read_sector(sector + i, dir_buf)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* e = (fat32_dir_entry_t*)(dir_buf + offset);
                if (e->name[0] == 0x00) goto next_dir;
                if (e->name[0] == 0xE5) continue;
                char entry_name[13];
                format_name(entry_name, e->name);
                if (strcmp(entry_name, name) == 0) {
                    entry = e;
                    entry_sector = sector + i;
                    found = 1;
                    break;
                }
            }
        }
        if (!found) {
            next_dir:
            dir = fat32_next_cluster_internal(dir);
        }
    }
    if (!found) {
        if (fat32_create_file(name) != 0) return -1;
        return fat32_write_file(name, data, size);
    }

    uint32_t first_cluster = (entry->first_cluster_high << 16) | entry->first_cluster_low;
    uint32_t total_clusters_needed = (size + 511) / 512;
    uint32_t current_cluster = first_cluster;
    uint32_t cluster_count = 0;

    if (first_cluster == 0) {
        current_cluster = find_free_cluster();
        if (current_cluster == 0) return -1;
        if (!mark_cluster_used(current_cluster)) return -1;
        entry->first_cluster_low = current_cluster & 0xFFFF;
        entry->first_cluster_high = (current_cluster >> 16) & 0xFFFF;
        first_cluster = current_cluster;
        cluster_count = 1;
    } else {
        uint32_t tmp = first_cluster;
        while (tmp < 0x0FFFFFF8) {
            cluster_count++;
            tmp = fat32_next_cluster_internal(tmp);
        }
    }

    if (total_clusters_needed > cluster_count) {
        uint32_t last = first_cluster;
        while (fat32_next_cluster_internal(last) < 0x0FFFFFF8) {
            last = fat32_next_cluster_internal(last);
        }
        for (uint32_t i = cluster_count; i < total_clusters_needed; i++) {
            uint32_t new_cluster = find_free_cluster();
            if (new_cluster == 0) return -1;
            if (!mark_cluster_used(new_cluster)) return -1;
            if (!set_next_cluster(last, new_cluster)) return -1;
            last = new_cluster;
        }
        if (!set_next_cluster(last, 0x0FFFFFF8)) return -1;
    }

    uint32_t bytes_written = 0;
    current_cluster = first_cluster;
    while (bytes_written < size && current_cluster < 0x0FFFFFF8) {
        uint32_t to_write = (size - bytes_written < 512) ? (size - bytes_written) : 512;
        uint8_t buffer[512];
        memset(buffer, 0, 512);
        memcpy(buffer, data + bytes_written, to_write);
        if (!write_cluster(current_cluster, buffer, to_write)) return -1;
        bytes_written += to_write;
        current_cluster = fat32_next_cluster_internal(current_cluster);
    }

    entry->file_size = size;
    if (!ata_write_sector(entry_sector, dir_buf)) return -1;

    serial_write_string("[FAT32] Escrito: ");
    serial_write_string(name);
    char buf[16];
    itoa(size, buf, 10);
    serial_write_string(buf);
    serial_write_string(" bytes\n");
    return 0;
}

/* -------------------- Directorios y navegación -------------------- */
uint32_t fat32_get_current_dir(void) { return current_dir_cluster; }

int fat32_set_current_dir(uint32_t cluster) {
    if (cluster < 2) return -1;
    current_dir_cluster = cluster;
    return 0;
}

int fat32_change_dir(const char* name) {
    if (!name) return -1;
    if (strcmp(name, "/") == 0 || strcmp(name, "\\") == 0) {
        current_dir_cluster = fs.root_cluster;
        return 0;
    }
    if (strcmp(name, "..") == 0) {
        // No implementado completamente – volver a raíz
        if (current_dir_cluster != fs.root_cluster)
            current_dir_cluster = fs.root_cluster;
        return 0;
    }
    uint32_t dir = current_dir_cluster;
    uint8_t buffer[512];
    uint32_t cluster_found = 0;
    while (dir < 0x0FFFFFF8 && !cluster_found) {
        uint32_t sector = fat32_cluster_to_sector(dir);
        for (uint32_t i = 0; i < fs.sectors_per_cluster; i++) {
            if (!ata_read_sector(sector + i, buffer)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* e = (fat32_dir_entry_t*)(buffer + offset);
                if (e->name[0] == 0x00) goto next_dir;
                if (e->name[0] == 0xE5) continue;
                if ((e->attributes & 0x10) == 0) continue;
                char entry_name[13];
                format_name(entry_name, e->name);
                if (strcmp(entry_name, name) == 0) {
                    cluster_found = (e->first_cluster_high << 16) | e->first_cluster_low;
                    break;
                }
            }
            if (cluster_found) break;
        }
        next_dir:
        if (!cluster_found) dir = fat32_next_cluster_internal(dir);
    }
    if (cluster_found == 0) return -1;
    current_dir_cluster = cluster_found;
    return 0;
}

int fat32_create_directory(const char* name) {
    if (!name || strlen(name) > 11) return -1;

    uint32_t dir = current_dir_cluster;
    uint8_t dir_buf[512];
    int found = 0;
    uint32_t target_sector = 0, target_offset = 0;
    while (dir < 0x0FFFFFF8 && !found) {
        uint32_t sector = fat32_cluster_to_sector(dir);
        for (uint32_t i = 0; i < fs.sectors_per_cluster && !found; i++) {
            if (!ata_read_sector(sector + i, dir_buf)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* e = (fat32_dir_entry_t*)(dir_buf + offset);
                if (e->name[0] == 0x00 || e->name[0] == 0xE5) {
                    target_sector = sector + i;
                    target_offset = offset;
                    found = 1;
                    break;
                }
            }
        }
        if (!found) dir = fat32_next_cluster_internal(dir);
    }
    if (!found) return -1;

    uint32_t new_cluster = find_free_cluster();
    if (new_cluster == 0) return -1;
    if (!mark_cluster_used(new_cluster)) return -1;

    uint8_t cluster_buf[512];
    memset(cluster_buf, 0, 512);
    fat32_dir_entry_t* dot = (fat32_dir_entry_t*)cluster_buf;
    dot->name[0] = '.';
    dot->attributes = 0x10;
    dot->first_cluster_low = new_cluster & 0xFFFF;
    dot->first_cluster_high = (new_cluster >> 16) & 0xFFFF;
    fat32_dir_entry_t* dotdot = (fat32_dir_entry_t*)(cluster_buf + 32);
    dotdot->name[0] = '.';
    dotdot->name[1] = '.';
    dotdot->attributes = 0x10;
    dotdot->first_cluster_low = (current_dir_cluster == fs.root_cluster) ? 0 : (current_dir_cluster & 0xFFFF);
    dotdot->first_cluster_high = (current_dir_cluster == fs.root_cluster) ? 0 : (current_dir_cluster >> 16);
    uint32_t new_sector = fat32_cluster_to_sector(new_cluster);
    if (!ata_write_sector(new_sector, cluster_buf)) return -1;

    fat32_dir_entry_t* entry = (fat32_dir_entry_t*)(dir_buf + target_offset);
    memset(entry, 0, 32);
    int i;
    for (i = 0; i < 8 && name[i] && name[i] != '.'; i++) entry->name[i] = name[i];
    for (; i < 8; i++) entry->name[i] = ' ';
    if (name[i] == '.') {
        i++;
        for (int j = 0; j < 3 && name[i + j]; j++) entry->name[8 + j] = name[i + j];
    } else {
        for (int j = 0; j < 3; j++) entry->name[8 + j] = ' ';
    }
    entry->attributes = 0x10;
    entry->first_cluster_low = new_cluster & 0xFFFF;
    entry->first_cluster_high = (new_cluster >> 16) & 0xFFFF;
    entry->file_size = 0;
    if (!ata_write_sector(target_sector, dir_buf)) return -1;

    serial_write_string("[FAT32] Directorio creado: ");
    serial_write_string(name);
    serial_write_string("\n");
    return 0;
}

int fat32_remove_directory(const char* name) {
    if (!name) return -1;

    uint32_t dir = current_dir_cluster;
    uint8_t dir_buf[512];
    int found = 0;
    uint32_t target_sector = 0, target_offset = 0;
    uint32_t cluster_to_delete = 0;
    while (dir < 0x0FFFFFF8 && !found) {
        uint32_t sector = fat32_cluster_to_sector(dir);
        for (uint32_t i = 0; i < fs.sectors_per_cluster && !found; i++) {
            if (!ata_read_sector(sector + i, dir_buf)) break;
            for (uint32_t offset = 0; offset < 512; offset += 32) {
                fat32_dir_entry_t* e = (fat32_dir_entry_t*)(dir_buf + offset);
                if (e->name[0] == 0x00) goto next_dir;
                if (e->name[0] == 0xE5) continue;
                if ((e->attributes & 0x10) == 0) continue;
                char entry_name[13];
                format_name(entry_name, e->name);
                if (strcmp(entry_name, name) == 0) {
                    target_sector = sector + i;
                    target_offset = offset;
                    cluster_to_delete = (e->first_cluster_high << 16) | e->first_cluster_low;
                    found = 1;
                    break;
                }
            }
        }
        if (!found) {
            next_dir:
            dir = fat32_next_cluster_internal(dir);
        }
    }
    if (!found) return -1;

    uint8_t child_buf[512];
    uint32_t child_sector = fat32_cluster_to_sector(cluster_to_delete);
    if (!ata_read_sector(child_sector, child_buf)) return -1;
    for (uint32_t offset = 64; offset < 512; offset += 32) {
        fat32_dir_entry_t* e = (fat32_dir_entry_t*)(child_buf + offset);
        if (e->name[0] == 0x00) break;
        if (e->name[0] != 0xE5) return -1;
    }

    fat32_dir_entry_t* entry = (fat32_dir_entry_t*)(dir_buf + target_offset);
    entry->name[0] = 0xE5;
    if (!ata_write_sector(target_sector, dir_buf)) return -1;

    uint32_t fat_offset = cluster_to_delete * 4;
    uint32_t fat_sector = fs.fat_start + (fat_offset / 512);
    uint32_t offset_in_sector = fat_offset % 512;
    uint8_t fat_buf[512];
    if (!ata_read_sector(fat_sector, fat_buf)) return -1;
    *(uint32_t*)(fat_buf + offset_in_sector) = 0;
    if (!ata_write_sector(fat_sector, fat_buf)) return -1;

    serial_write_string("[FAT32] Directorio eliminado: ");
    serial_write_string(name);
    serial_write_string("\n");
    return 0;
}