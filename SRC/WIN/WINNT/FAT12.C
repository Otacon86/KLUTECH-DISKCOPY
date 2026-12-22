#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "FAT12.H"

static u16 GetFatSectors(const GEOMETRY *geo)
{
    if (!geo) return 9;
    if (geo->sectors == 9)  return 2;
    if (geo->sectors == 15) return 7;
    if (geo->sectors == 18) return 9;
    if (geo->sectors == 21) return 10;
    return 9;
}

static void GetBootSectorParams(const GEOMETRY *geo, u32 *out_root_entries, u32 *out_fat_offset,
                                u32 *out_root_offset, u32 *out_data_offset, u32 *out_sectors_per_cluster)
{
    u32 root_entries = 224;
    u32 spc = 1;
    u16 fat_sectors = GetFatSectors(geo);

    if (geo) {
        if (geo->total_bytes == 737280UL) {
            root_entries = 112;
            spc = 2;
        } else if (geo->total_bytes == 368640UL) {
            root_entries = 112;
            spc = 1;
        } else if (geo->total_bytes == 1720320UL) {
            root_entries = 240;
            spc = 1;
        }
    }

    *out_root_entries = root_entries;
    *out_sectors_per_cluster = spc;
    *out_fat_offset = 512UL;
    *out_root_offset = 512UL * (1UL + 2UL * (u32)fat_sectors);
    *out_data_offset = *out_root_offset + (((root_entries * 32UL) + 511UL) / 512UL) * 512UL;
}

static u16 FAT12_ReadEntry(const u8 *fat_tbl, u32 fat_bytes, u16 cluster)
{
    u32 idx = (u32)cluster + ((u32)cluster / 2u);
    u16 val;
    if (idx + 1u >= fat_bytes) return 0x0FFF;
    val = (u16)fat_tbl[idx] | ((u16)fat_tbl[idx + 1u] << 8);
    return (cluster & 1u) ? (val >> 4) : (val & 0x0FFFu);
}

static void FAT12_WriteEntry(u8 *fat_tbl, u32 fat_bytes, u16 cluster, u16 value)
{
    u32 idx = (u32)cluster + ((u32)cluster / 2u);
    u16 val;
    if (idx + 1u >= fat_bytes) return;
    val = (u16)fat_tbl[idx] | ((u16)fat_tbl[idx + 1u] << 8);
    if (cluster & 1u) {
        val = (u16)((val & 0x000Fu) | ((value & 0x0FFFu) << 4));
    } else {
        val = (u16)((val & 0xF000u) | (value & 0x0FFFu));
    }
    fat_tbl[idx] = (u8)(val & 0xFFu);
    fat_tbl[idx + 1u] = (u8)((val >> 8) & 0xFFu);
}

static void Format83Name(const char *src, char out11[11])
{
    const char *dot;
    int name_len, i, j;

    memset(out11, ' ', 11);
    if (!src || !src[0]) return;

    if (strcmp(src, ".") == 0) {
        out11[0] = '.';
        return;
    }
    if (strcmp(src, "..") == 0) {
        out11[0] = '.';
        out11[1] = '.';
        return;
    }

    dot = strrchr(src, '.');
    if (dot && dot != src) {
        name_len = (int)(dot - src);
        if (name_len > 8) name_len = 8;
        for (i = 0; i < name_len; i++) {
            char c = src[i];
            if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
            out11[i] = c;
        }
        for (j = 0; j < 3 && dot[1 + j] != '\0'; j++) {
            char c = dot[1 + j];
            if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
            out11[8 + j] = c;
        }
    } else {
        name_len = (int)strlen(src);
        if (name_len > 8) name_len = 8;
        for (i = 0; i < name_len; i++) {
            char c = src[i];
            if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
            out11[i] = c;
        }
    }
}

static void FormatDirEntryDisplayName(const char name11[11], char *out, int max_len)
{
    char base[9], ext[4];
    int n = 8, e = 3;

    if (!out || max_len <= 0) return;

    if (name11[0] == '.' && name11[1] == ' ') {
        lstrcpyn(out, ".", max_len);
        return;
    }
    if (name11[0] == '.' && name11[1] == '.' && name11[2] == ' ') {
        lstrcpyn(out, "..", max_len);
        return;
    }

    memcpy(base, name11, 8);
    base[8] = '\0';
    memcpy(ext, name11 + 8, 3);
    ext[3] = '\0';

    while (n > 0 && base[n - 1] == ' ') base[--n] = '\0';
    while (e > 0 && ext[e - 1] == ' ') ext[--e] = '\0';

    if (e > 0) wsprintf(out, "%s.%s", base, ext);
    else lstrcpyn(out, base, max_len);
}

int FAT12_FormatImage(u8 *image_buffer, const GEOMETRY *geo, const char *label)
{
    u8 boot_sector[512];
    u32 root_entries = 224, fat_offset = 512, root_offset = 0, data_offset = 0, spc = 1;
    u32 total_sectors;
    u16 fat_sectors;
    char padded_label[11];

    if (!image_buffer || !geo) return 0;
    memset(image_buffer, 0, geo->total_bytes);
    GetBootSectorParams(geo, &root_entries, &fat_offset, &root_offset, &data_offset, &spc);

    total_sectors = geo->total_bytes / 512UL;
    fat_sectors = GetFatSectors(geo);

    memset(boot_sector, 0, sizeof(boot_sector));
    boot_sector[0] = 0xEB; boot_sector[1] = 0x3C; boot_sector[2] = 0x90;
    memcpy(&boot_sector[3], "MSWIN4.1", 8);
    *(u16 *)&boot_sector[11] = 512;
    boot_sector[13] = (u8)spc;
    *(u16 *)&boot_sector[14] = 1;
    boot_sector[16] = 2;
    *(u16 *)&boot_sector[17] = (u16)root_entries;
    *(u16 *)&boot_sector[19] = (u16)total_sectors;
    boot_sector[21] = 0xF0;
    *(u16 *)&boot_sector[22] = fat_sectors;
    *(u16 *)&boot_sector[24] = geo->sectors;
    *(u16 *)&boot_sector[26] = geo->heads;
    boot_sector[38] = 0x29;
    *(u32 *)&boot_sector[39] = 0x12345678UL;

    memset(padded_label, ' ', sizeof(padded_label));
    if (label && label[0]) {
        int len = (int)strlen(label);
        if (len > 11) len = 11;
        memcpy(padded_label, label, len);
    } else {
        memcpy(padded_label, "NO NAME    ", 11);
    }
    memcpy(&boot_sector[43], padded_label, 11);
    memcpy(&boot_sector[54], "FAT12   ", 8);
    boot_sector[510] = 0x55;
    boot_sector[511] = 0xAA;

    memcpy(image_buffer, boot_sector, 512);

    {
        u32 fat_bytes = (u32)fat_sectors * 512UL;
        u8 *fat1 = image_buffer + fat_offset;
        u8 *fat2 = fat1 + fat_bytes;
        fat1[0] = 0xF0; fat1[1] = 0xFF; fat1[2] = 0xFF;
        memcpy(fat2, fat1, fat_bytes);
    }

    if (label && label[0]) {
        FAT12_DIR_ENTRY *root_dir = (FAT12_DIR_ENTRY *)(image_buffer + root_offset);
        memcpy(root_dir[0].name, padded_label, 11);
        root_dir[0].attr = 0x08;
        root_dir[0].date = (u16)(((1986 - 1980) << 9) | (5 << 5) | 28);
        root_dir[0].time = 0;
        root_dir[0].cluster = 0;
        root_dir[0].size = 0;
    }
    return 1;
}

static void FAT12_ReadClusterDir(const u8 *image_buffer, u32 image_size,
                                 u32 fat_offset, u32 fat_bytes, u32 data_offset, u32 cluster_bytes,
                                 u16 start_cluster,
                                 void (*callback)(const char *name, u32 size, int is_dir, u16 date, u16 time, u8 attr, u16 start_cluster))
{
    const u8 *fat_tbl = image_buffer + fat_offset;
    u16 cluster = start_cluster;
    u32 guard = 0;

    if (cluster_bytes == 0 || fat_offset + fat_bytes > image_size) return;

    while (cluster >= 0x002 && cluster < 0xFF8 && guard++ < 4096u) {
        u32 off = data_offset + (u32)(cluster - 2) * cluster_bytes;
        const FAT12_DIR_ENTRY *dir;
        int max_entries, i;

        if (off + cluster_bytes > image_size) break;
        dir = (const FAT12_DIR_ENTRY *)(image_buffer + off);
        max_entries = (int)(cluster_bytes / sizeof(FAT12_DIR_ENTRY));

        for (i = 0; i < max_entries; i++) {
            char disp[32];
            if (dir[i].name[0] == 0x00) return;
            if ((u8)dir[i].name[0] == 0xE5) continue;
            if (dir[i].attr & 0x08) continue;
            if (dir[i].attr == 0x0F) continue;
            FormatDirEntryDisplayName(dir[i].name, disp, sizeof(disp));
            callback(disp, dir[i].size, (dir[i].attr & 0x10) ? 1 : 0,
                     dir[i].date, dir[i].time, dir[i].attr, dir[i].cluster);
        }
        cluster = FAT12_ReadEntry(fat_tbl, fat_bytes, cluster);
    }
}

int FAT12_ReadDirectory(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                        u16 start_cluster,
                        void (*callback)(const char *name, u32 size, int is_dir, u16 date, u16 time, u8 attr, u16 start_cluster))
{
    u32 root_entries, fat_offset, root_offset, data_offset, spc;
    u32 hdr_off = is_mk86 ? (u32)sizeof(MK86_HEADER) : 0UL;
    u32 fat_bytes = (u32)GetFatSectors(geo) * 512UL;
    u32 cluster_bytes;

    if (!image_buffer || !geo || !callback) return 0;
    GetBootSectorParams(geo, &root_entries, &fat_offset, &root_offset, &data_offset, &spc);
    cluster_bytes = spc * 512UL;
    fat_offset += hdr_off;
    root_offset += hdr_off;
    data_offset += hdr_off;

    if (start_cluster == 0) {
        if (root_offset + (root_entries * sizeof(FAT12_DIR_ENTRY)) > image_size) return 0;
        {
            const FAT12_DIR_ENTRY *dir = (const FAT12_DIR_ENTRY *)(image_buffer + root_offset);
            int i;
            for (i = 0; i < (int)root_entries; i++) {
                char disp[32];
                if (dir[i].name[0] == 0x00) break;
                if ((u8)dir[i].name[0] == 0xE5) continue;
                if (dir[i].attr & 0x08) continue;
                if (dir[i].attr == 0x0F) continue;
                FormatDirEntryDisplayName(dir[i].name, disp, sizeof(disp));
                callback(disp, dir[i].size, (dir[i].attr & 0x10) ? 1 : 0,
                         dir[i].date, dir[i].time, dir[i].attr, dir[i].cluster);
            }
        }
    } else {
        FAT12_ReadClusterDir(image_buffer, image_size, fat_offset, fat_bytes, data_offset,
                             cluster_bytes, start_cluster, callback);
    }
    return 1;
}

int FAT12_ReadDirectoryInDir(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                              u16 dir_cluster,
                              void (*callback)(const char *name, u32 size, int is_dir, u16 date, u16 time, u8 attr, u16 start_cluster))
{
    return FAT12_ReadDirectory(image_buffer, image_size, geo, is_mk86, dir_cluster, callback);
}

static const FAT12_DIR_ENTRY *FAT12_FindEntryInDir(const u8 *image_buffer, u32 image_size,
                                                   const GEOMETRY *geo, int is_mk86,
                                                   u16 dir_cluster, const char target11[11])
{
    u32 root_entries, fat_offset, root_offset, data_offset, spc;
    u32 hdr_off = is_mk86 ? (u32)sizeof(MK86_HEADER) : 0UL;
    u32 fat_bytes = (u32)GetFatSectors(geo) * 512UL;
    u32 cluster_bytes;

    GetBootSectorParams(geo, &root_entries, &fat_offset, &root_offset, &data_offset, &spc);
    cluster_bytes = spc * 512UL;
    fat_offset += hdr_off;
    root_offset += hdr_off;
    data_offset += hdr_off;

    if (dir_cluster == 0) {
        const FAT12_DIR_ENTRY *dir;
        int i;
        if (root_offset + (root_entries * sizeof(FAT12_DIR_ENTRY)) > image_size) return NULL;
        dir = (const FAT12_DIR_ENTRY *)(image_buffer + root_offset);
        for (i = 0; i < (int)root_entries; i++) {
            if (dir[i].name[0] == 0x00) break;
            if ((u8)dir[i].name[0] == 0xE5) continue;
            if (dir[i].attr & 0x08) continue;
            if (dir[i].attr == 0x0F) continue;
            if (memcmp(dir[i].name, target11, 11) == 0) return &dir[i];
        }
    } else {
        const u8 *fat_tbl = image_buffer + fat_offset;
        u16 cluster = dir_cluster;
        u32 guard = 0;

        while (cluster >= 0x002 && cluster < 0xFF8 && guard++ < 4096u) {
            u32 off = data_offset + (u32)(cluster - 2) * cluster_bytes;
            const FAT12_DIR_ENTRY *dir;
            int max_entries, i;

            if (off + cluster_bytes > image_size) break;
            dir = (const FAT12_DIR_ENTRY *)(image_buffer + off);
            max_entries = (int)(cluster_bytes / sizeof(FAT12_DIR_ENTRY));
            for (i = 0; i < max_entries; i++) {
                if (dir[i].name[0] == 0x00) return NULL;
                if ((u8)dir[i].name[0] == 0xE5) continue;
                if (dir[i].attr & 0x08) continue;
                if (dir[i].attr == 0x0F) continue;
                if (memcmp(dir[i].name, target11, 11) == 0) return &dir[i];
            }
            cluster = FAT12_ReadEntry(fat_tbl, fat_bytes, cluster);
        }
    }
    return NULL;
}

int FAT12_GetLabel(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                   char *label_buf, int max_len)
{
    u32 root_entries, fat_offset, root_offset, data_offset, spc;
    u32 hdr_off = is_mk86 ? (u32)sizeof(MK86_HEADER) : 0UL;
    int i;
    const FAT12_DIR_ENTRY *dir;

    if (!image_buffer || !geo || !label_buf || max_len <= 0) return 0;
    lstrcpy(label_buf, "NO-LABEL");

    GetBootSectorParams(geo, &root_entries, &fat_offset, &root_offset, &data_offset, &spc);
    root_offset += hdr_off;
    if (root_offset + (root_entries * sizeof(FAT12_DIR_ENTRY)) > image_size) return 0;

    dir = (const FAT12_DIR_ENTRY *)(image_buffer + root_offset);
    for (i = 0; i < (int)root_entries; i++) {
        if (dir[i].name[0] == 0x00) break;
        if ((u8)dir[i].name[0] == 0xE5) continue;
        if (dir[i].attr & 0x08) {
            int j, end = 11;
            while (end > 0 && dir[i].name[end - 1] == ' ') end--;
            if (end >= max_len) end = max_len - 1;
            for (j = 0; j < end; j++) label_buf[j] = dir[i].name[j];
            label_buf[end] = '\0';
            return 1;
        }
    }
    return 0;
}

int FAT12_SetLabel(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86, const char *label)
{
    u32 root_entries, fat_offset, root_offset, data_offset, spc;
    u32 hdr_off = is_mk86 ? (u32)sizeof(MK86_HEADER) : 0UL;
    int i;
    FAT12_DIR_ENTRY *dir;
    char padded_label[11];

    if (!image_buffer || !geo) return 0;
    GetBootSectorParams(geo, &root_entries, &fat_offset, &root_offset, &data_offset, &spc);
    root_offset += hdr_off;
    if (root_offset + (root_entries * sizeof(FAT12_DIR_ENTRY)) > image_size) return 0;

    memset(padded_label, ' ', sizeof(padded_label));
    if (label) {
        int len = (int)strlen(label);
        if (len > 11) len = 11;
        memcpy(padded_label, label, len);
    }

    dir = (FAT12_DIR_ENTRY *)(image_buffer + root_offset);
    for (i = 0; i < (int)root_entries; i++) {
        if (dir[i].attr & 0x08) {
            memcpy(dir[i].name, padded_label, 11);
            return 1;
        }
    }
    for (i = 0; i < (int)root_entries; i++) {
        if (dir[i].name[0] == 0x00 || (u8)dir[i].name[0] == 0xE5) {
            memcpy(dir[i].name, padded_label, 11);
            dir[i].attr = 0x08;
            dir[i].date = (u16)(((1986 - 1980) << 9) | (5 << 5) | 28);
            dir[i].time = 0;
            dir[i].cluster = 0;
            dir[i].size = 0;
            return 1;
        }
    }
    return 0;
}

int FAT12_ExtractFileInDir(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                          u16 dir_cluster, const char *filename, const char *dest_filepath)
{
    u32 root_entries, fat_offset, root_offset, data_offset, spc;
    u32 hdr_off = is_mk86 ? (u32)sizeof(MK86_HEADER) : 0UL;
    u32 fat_bytes = (u32)GetFatSectors(geo) * 512UL;
    char target11[11];
    const FAT12_DIR_ENTRY *target;
    FILE *f;

    if (!image_buffer || !geo || !filename || !dest_filepath) return 0;
    GetBootSectorParams(geo, &root_entries, &fat_offset, &root_offset, &data_offset, &spc);
    fat_offset += hdr_off;
    root_offset += hdr_off;
    data_offset += hdr_off;

    Format83Name(filename, target11);
    target = FAT12_FindEntryInDir(image_buffer, image_size, geo, is_mk86, dir_cluster, target11);
    if (!target || (target->attr & 0x10)) return 0;

    f = fopen(dest_filepath, "wb");
    if (!f) return 0;

    if (target->size > 0) {
        u16 cluster = target->cluster;
        u32 remaining = target->size;
        const u8 *fat_tbl = image_buffer + fat_offset;
        u32 cluster_bytes = spc * 512UL;
        u32 guard = 0;

        while (cluster >= 0x002 && cluster < 0xFF8 && remaining > 0 && guard++ < 4096u) {
            u32 off = data_offset + (u32)(cluster - 2) * cluster_bytes;
            u32 chunk = (remaining < cluster_bytes) ? remaining : cluster_bytes;
            if (off + chunk > image_size) break;
            fwrite(image_buffer + off, 1, chunk, f);
            remaining -= chunk;
            cluster = FAT12_ReadEntry(fat_tbl, fat_bytes, cluster);
        }
    }
    fclose(f);
    return 1;
}

int FAT12_ExtractFile(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                      const char *filename, const char *dest_filepath)
{
    return FAT12_ExtractFileInDir(image_buffer, image_size, geo, is_mk86, 0, filename, dest_filepath);
}

int FAT12_RemoveFileInDir(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                           u16 dir_cluster, const char *filename)
{
    u32 root_entries, fat_offset, root_offset, data_offset, spc;
    u32 hdr_off = is_mk86 ? (u32)sizeof(MK86_HEADER) : 0UL;
    u32 fat_bytes = (u32)GetFatSectors(geo) * 512UL;
    char target11[11];
    FAT12_DIR_ENTRY *target;

    if (!image_buffer || !geo || !filename) return 0;
    GetBootSectorParams(geo, &root_entries, &fat_offset, &root_offset, &data_offset, &spc);
    fat_offset += hdr_off;
    root_offset += hdr_off;
    data_offset += hdr_off;

    Format83Name(filename, target11);
    target = (FAT12_DIR_ENTRY *)FAT12_FindEntryInDir(image_buffer, image_size, geo, is_mk86, dir_cluster, target11);
    if (!target || (target->attr & 0x10)) return 0;

    {
        u16 cluster = target->cluster;
        u8 *fat1 = image_buffer + fat_offset;
        u8 *fat2 = fat1 + fat_bytes;
        u32 guard = 0;

        while (cluster >= 0x002 && cluster < 0xFF8 && guard++ < 4096u) {
            u16 next = FAT12_ReadEntry(fat1, fat_bytes, cluster);
            FAT12_WriteEntry(fat1, fat_bytes, cluster, 0x000);
            cluster = next;
        }
        memcpy(fat2, fat1, fat_bytes);
        target->name[0] = (char)0xE5;
    }
    return 1;
}

int FAT12_RemoveFile(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86, const char *filename)
{
    return FAT12_RemoveFileInDir(image_buffer, image_size, geo, is_mk86, 0, filename);
}

int FAT12_AddFileInDir(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                        u16 dir_cluster, const char *src_filepath, const char *dest_filename)
{
    u32 root_entries, fat_offset, root_offset, data_offset, spc;
    u32 hdr_off = is_mk86 ? (u32)sizeof(MK86_HEADER) : 0UL;
    u32 fat_bytes = (u32)GetFatSectors(geo) * 512UL;
    u32 cluster_bytes, needed_clusters, max_clusters;
    u8 *fat1, *fat2, *file_data = NULL;
    u32 file_size = 0;
    u16 *alloc_list = NULL;
    u32 found = 0, c, k;
    FAT12_DIR_ENTRY *slot = NULL;
    FILE *f;

    if (!image_buffer || !geo || !src_filepath || !dest_filename) return 0;
    GetBootSectorParams(geo, &root_entries, &fat_offset, &root_offset, &data_offset, &spc);
    fat_offset += hdr_off;
    root_offset += hdr_off;
    data_offset += hdr_off;

    if (fat_offset + fat_bytes * 2UL > image_size || data_offset >= image_size) return 0;

    f = fopen(src_filepath, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    file_size = (u32)ftell(f);
    fseek(f, 0, SEEK_SET);
    if (file_size == 0) { fclose(f); return 0; }

    file_data = (u8 *)malloc(file_size);
    if (!file_data || fread(file_data, 1, file_size, f) != file_size) {
        free(file_data);
        fclose(f);
        return 0;
    }
    fclose(f);

    if (dir_cluster == 0) {
        FAT12_DIR_ENTRY *dir = (FAT12_DIR_ENTRY *)(image_buffer + root_offset);
        int i;
        for (i = 0; i < (int)root_entries; i++) {
            if (dir[i].name[0] == 0x00 || (u8)dir[i].name[0] == 0xE5) {
                slot = &dir[i];
                break;
            }
        }
    } else {
        u16 cluster = dir_cluster;
        u32 guard = 0;
        cluster_bytes = spc * 512UL;
        while (cluster >= 0x002 && cluster < 0xFF8 && guard++ < 4096u && !slot) {
            u32 off = data_offset + (u32)(cluster - 2) * cluster_bytes;
            FAT12_DIR_ENTRY *dir;
            int max_entries, i;
            if (off + cluster_bytes > image_size) break;
            dir = (FAT12_DIR_ENTRY *)(image_buffer + off);
            max_entries = (int)(cluster_bytes / sizeof(FAT12_DIR_ENTRY));
            for (i = 0; i < max_entries; i++) {
                if (dir[i].name[0] == 0x00 || (u8)dir[i].name[0] == 0xE5) {
                    slot = &dir[i];
                    break;
                }
            }
            cluster = FAT12_ReadEntry(image_buffer + fat_offset, fat_bytes, cluster);
        }
    }

    if (!slot) { free(file_data); return 0; }

    cluster_bytes = spc * 512UL;
    needed_clusters = (file_size + cluster_bytes - 1UL) / cluster_bytes;
    max_clusters = ((image_size - data_offset) / cluster_bytes) + 2UL;

    alloc_list = (u16 *)malloc(needed_clusters * sizeof(u16));
    if (!alloc_list) { free(file_data); return 0; }

    fat1 = image_buffer + fat_offset;
    fat2 = fat1 + fat_bytes;

    for (c = 2; c < max_clusters && found < needed_clusters; c++) {
        if (FAT12_ReadEntry(fat1, fat_bytes, (u16)c) == 0x000) {
            alloc_list[found++] = (u16)c;
        }
    }
    if (found < needed_clusters) {
        free(alloc_list);
        free(file_data);
        return 0;
    }

    for (k = 0; k < needed_clusters; k++) {
        u16 cur = alloc_list[k];
        u16 next_val = (k + 1UL < needed_clusters) ? alloc_list[k + 1UL] : 0x0FFF;
        u32 off = data_offset + (u32)(cur - 2) * cluster_bytes;
        u32 src_off = k * cluster_bytes;
        u32 chunk = (file_size - src_off < cluster_bytes) ? (file_size - src_off) : cluster_bytes;

        memset(image_buffer + off, 0, cluster_bytes);
        memcpy(image_buffer + off, file_data + src_off, chunk);
        FAT12_WriteEntry(fat1, fat_bytes, cur, next_val);
    }
    memcpy(fat2, fat1, fat_bytes);

    Format83Name(dest_filename, slot->name);
    slot->attr = 0x20;
    slot->date = (u16)(((1986 - 1980) << 9) | (5 << 5) | 28);
    slot->time = 0;
    slot->cluster = alloc_list[0];
    slot->size = file_size;

    free(alloc_list);
    free(file_data);
    return 1;
}

int FAT12_AddFile(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                  const char *src_filepath, const char *dest_filename)
{
    return FAT12_AddFileInDir(image_buffer, image_size, geo, is_mk86, 0, src_filepath, dest_filename);
}