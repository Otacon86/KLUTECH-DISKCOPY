#ifndef KDCOMMON_H
#define KDCOMMON_H

/* Gemeinsame Typen (plattformunabhängig) */
#ifndef U8_DEFINED
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;
#define U8_DEFINED
#endif

#ifndef GEOMETRY_TYPE_DEFINED
#define GEOMETRY_TYPE_DEFINED
typedef struct GEOMETRY {
    const char *name;
    u16 cylinders;
    u16 heads;
    u16 sectors;
    u32 total_bytes;
} GEOMETRY;
#endif

#ifndef MK86_HEADER_DEFINED
#define MK86_HEADER_DEFINED
#pragma pack(push, 1)
typedef struct {
    char magic[4];      /* "MK86" */
    u16  version;       /* 0x0100 */
    u8   media_type;
    u8   cylinders;
    u8   heads;
    u8   sectors;
    u16  sector_size;   /* 512 */
    u32  data_crc32;
    char label[12];
    u8   reserved[4];
} MK86_HEADER;
#pragma pack(pop)
#endif


/* --- CRC32 (CRC.C) --- */
void    Common_InitCRC32(void);
u32     Common_UpdateCRC32(u32 crc, const u8 *buf, u16 len);

/* --- Geometrie (GEOM.C) --- */
const struct GEOMETRY *Common_Img_DetectBySize(u32 size);
const struct GEOMETRY *Common_Geo_GetDefault(void);

/* --- String-Helfer (STRUTIL.C) --- */
char    Common_ToUpperCh(char c);
int     Common_EndsWithICase(const char *str, const char *suffix);
void    Common_EnsureM86Extension(char *fname, int buf_size);

#endif /* KDCOMMON_H */
