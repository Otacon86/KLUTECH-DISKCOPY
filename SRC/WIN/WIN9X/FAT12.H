#ifndef FAT12_H
#define FAT12_H

#include "KDCOMMON.H"

#pragma pack(push, 1)
typedef struct {
    char name[11];
    u8   attr;
    u8   reserved[10];
    u16  time;
    u16  date;
    u16  cluster;
    u32  size;
} FAT12_DIR_ENTRY;
#pragma pack(pop)

int  FAT12_FormatImage(u8 *image_buffer, const GEOMETRY *geo, const char *label);

int  FAT12_ReadDirectory(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                       u16 start_cluster,
                       void (*callback)(const char *name, u32 size, int is_dir, u16 date, u16 time, u8 attr, u16 start_cluster));

int  FAT12_ReadDirectoryInDir(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                              u16 dir_cluster,
                              void (*callback)(const char *name, u32 size, int is_dir, u16 date, u16 time, u8 attr, u16 start_cluster));

int  FAT12_AddFile(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                   const char *src_filepath, const char *dest_filename);
int  FAT12_AddFileInDir(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                        u16 dir_cluster, const char *src_filepath, const char *dest_filename);

int  FAT12_RemoveFile(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86, const char *filename);
int  FAT12_RemoveFileInDir(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                           u16 dir_cluster, const char *filename);

int  FAT12_ExtractFile(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                       const char *filename, const char *dest_filepath);
int  FAT12_ExtractFileInDir(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                          u16 dir_cluster, const char *filename, const char *dest_filepath);

int  FAT12_SetLabel(u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86, const char *label);
int  FAT12_GetLabel(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86,
                  char *label_buf, int max_len);

#endif /* FAT12_H */