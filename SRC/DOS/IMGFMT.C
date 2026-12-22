#include "kdskcpy.h"
#include "../COMMON/KDCOMMON.H"

#define IO_CHUNK_FAST 16384U
#define IO_CHUNK_MIN   4096U

static u8 far *AllocFarIOBuf(u16 *out_chunk_size)
{
    u8 far *p;

    p = (u8 far *)_fmalloc((size_t)IO_CHUNK_FAST);
    if (p) {
        *out_chunk_size = IO_CHUNK_FAST;
        return p;
    }
    p = (u8 far *)_fmalloc((size_t)IO_CHUNK_MIN);
    if (p) {
        *out_chunk_size = IO_CHUNK_MIN;
        return p;
    }
    *out_chunk_size = 0U;
    return NULL;
}

static int StreamXMS_ToFile(FILE *fp, u16 xms_handle, u32 total, u8 far *buf, u16 buf_size, u32 *out_crc, const char *title, const char *filename)
{
    u32 offset;
    u32 crc;
    u16 chunk;
    int pct;

    crc = 0xFFFFFFFFUL;
    offset = 0UL;
    while (offset < total) {
        if (total > 0UL) {
            pct = (int)((offset * 100UL) / total);
            UI_ShowProgressBox(title, filename, pct);
        }
        chunk = (u16)((total - offset > (u32)buf_size) ? buf_size : (total - offset));
        if (XMS_CopyFromXMS(buf, xms_handle, offset, (u32)chunk) != 0) {
            return -4;
        }
        if (out_crc) {
            crc = Common_UpdateCRC32(crc, buf, chunk);
        }
        if (fwrite(buf, 1, chunk, fp) != chunk) {
            return -5;
        }
        offset += (u32)chunk;
    }
    UI_ShowProgressBox(title, filename, 100);
    if (out_crc) {
        *out_crc = crc ^ 0xFFFFFFFFUL;
    }
    return 0;
}

static int StreamFile_ToXMS(FILE *fp, u16 xms_handle, u32 total, u8 far *buf, u16 buf_size, u32 *out_crc, const char *title, const char *filename)
{
    u32 offset;
    u32 crc;
    u16 chunk;
    int pct;

    crc = 0xFFFFFFFFUL;
    offset = 0UL;
    while (offset < total) {
        if (total > 0UL) {
            pct = (int)((offset * 100UL) / total);
            UI_ShowProgressBox(title, filename, pct);
        }
        chunk = (u16)((total - offset > (u32)buf_size) ? buf_size : (total - offset));
        if (fread(buf, 1, chunk, fp) != chunk) {
            return -4;
        }
        if (out_crc) {
            crc = Common_UpdateCRC32(crc, buf, chunk);
        }
        if (XMS_CopyToXMS(xms_handle, offset, buf, (u32)chunk) != 0) {
            return -5;
        }
        offset += (u32)chunk;
    }
    UI_ShowProgressBox(title, filename, 100);
    if (out_crc) {
        *out_crc = crc ^ 0xFFFFFFFFUL;
    }
    return 0;
}


int Img_SaveMK86(const char *filename, u16 xms_handle, const GEOMETRY *geo, const char *label)
{
    FILE *fp;
    MK86_HEADER hdr;
    u8 far *buf;
    u16 buf_size;
    u32 crc;
    int res;

    if (!filename || !filename[0] || !geo || geo->total_bytes == 0UL) {
        return -1;
    }
    if (xms_handle == 0xFFFF) {
        return -9; /* XMS Handle ungültig */
    }
    if (!xms_handle) {
        return -8;  /* Kein Image im XMS geladen (ungueltiger XMS-Handle) */
    }

    Common_InitCRC32();
    buf = AllocFarIOBuf(&buf_size);
    if (!buf) {
        return -1;
    }

    fp = fopen(filename, "wb");
    if (!fp) {
        _ffree(buf);
        return -2;
    }

    memset(&hdr, 0, sizeof(hdr));
    memcpy(hdr.magic, "MK86", 4);
    hdr.version     = 0x0100;
    hdr.cylinders   = (u8)geo->cylinders;
    hdr.heads       = (u8)geo->heads;
    hdr.sectors     = (u8)geo->sectors;
    hdr.sector_size = 512;
    if (label && label[0]) {
        strncpy(hdr.label, label, 11);
        hdr.label[11] = '\0';
    }

    if (fwrite(&hdr, sizeof(hdr), 1, fp) != 1) {
        fclose(fp);
        _ffree(buf);
        return -3;
    }

    res = StreamXMS_ToFile(fp, xms_handle, geo->total_bytes, buf, buf_size, &crc, "Speichere MK86 Image", filename);
    if (res != 0) {
        fclose(fp);
        _ffree(buf);
        return res;
    }

    hdr.data_crc32 = crc;
    if (fflush(fp) != 0 || fseek(fp, 0L, SEEK_SET) != 0 ||
        fwrite(&hdr, sizeof(hdr), 1, fp) != 1) {
        fclose(fp);
        _ffree(buf);
        return -6;
    }

    if (fclose(fp) != 0) {
        _ffree(buf);
        return -7;
    }

    _ffree(buf);
    return 0;
}

int Img_LoadMK86(const char *filename, u16 xms_handle, GEOMETRY *geo)
{
    FILE *fp;
    MK86_HEADER hdr;
    const GEOMETRY *detected;
    u8 far *buf;
    u16 buf_size;
    u32 total;
    u32 crc;
    int res;

    if (!filename || !filename[0] || !geo) {
        return -1;
    }

    Common_InitCRC32();
    fp = fopen(filename, "rb");
    if (!fp) {
        return -1;
    }

    if (fread(&hdr, sizeof(hdr), 1, fp) != 1 || memcmp(hdr.magic, "MK86", 4) != 0) {
        fclose(fp);
        return -2;
    }
    if (hdr.cylinders == 0 || hdr.heads == 0 || hdr.sectors == 0 || hdr.sector_size != 512) {
        fclose(fp);
        return -2;
    }
    total = (u32)hdr.cylinders * (u32)hdr.heads * (u32)hdr.sectors * (u32)hdr.sector_size;
    if (total == 0UL || total > 2097152UL) {
        fclose(fp);
        return -2;
    }

    buf = AllocFarIOBuf(&buf_size);
    if (!buf) {
        fclose(fp);
        return -3;
    }

    res = StreamFile_ToXMS(fp, xms_handle, total, buf, buf_size, &crc, "Lade MK86 Image", filename);
    fclose(fp);
    _ffree(buf);
    if (res != 0) {
        return res;
    }
    if (crc != hdr.data_crc32) {
        return -6;
    }

    detected = Common_Img_DetectBySize(total);
    geo->name        = detected ? detected->name : "MK86 Image";
    geo->cylinders   = hdr.cylinders;
    geo->heads       = hdr.heads;
    geo->sectors     = hdr.sectors;
    geo->total_bytes = total;
    return 0;
}

int Img_SaveRaw(const char *filename, u16 xms_handle, const GEOMETRY *geo)
{
    FILE *fp;
    u8 far *buf;
    u16 buf_size;
    int res;

    if (!filename || !filename[0] || !geo || geo->total_bytes == 0UL) {
        return -1;
    }
    if (!xms_handle) {
        return -8;  /* Kein Image im XMS geladen (ungueltiger XMS-Handle) */
    }

    buf = AllocFarIOBuf(&buf_size);
    if (!buf) {
        return -1;
    }

    fp = fopen(filename, "wb");
    if (!fp) {
        _ffree(buf);
        return -2;
    }

    res = StreamXMS_ToFile(fp, xms_handle, geo->total_bytes, buf, buf_size, NULL, "Speichere Raw-Image", filename);
    if (res != 0) {
        fclose(fp);
        _ffree(buf);
        return res;
    }

    if (fclose(fp) != 0) {
        _ffree(buf);
        return -6;
    }

    _ffree(buf);
    return 0;
}

int Img_LoadRaw(const char *filename, u16 xms_handle, GEOMETRY *geo)
{
    FILE *fp;
    const GEOMETRY *detected;
    u8 far *buf;
    u16 buf_size;
    long fsize;
    int res;

    if (!filename || !filename[0] || !geo) {
        return -1;
    }

    fp = fopen(filename, "rb");
    if (!fp) {
        return -1;
    }

    if (fseek(fp, 0L, SEEK_END) != 0) {
        fclose(fp);
        return -1;
    }
    fsize = ftell(fp);
    if (fsize <= 0L || fseek(fp, 0L, SEEK_SET) != 0) {
        fclose(fp);
        return -2;
    }

    detected = Common_Img_DetectBySize((u32)fsize);
    if (!detected) {
        fclose(fp);
        return -2;
    }

    buf = AllocFarIOBuf(&buf_size);
    if (!buf) {
        fclose(fp);
        return -3;
    }

    res = StreamFile_ToXMS(fp, xms_handle, detected->total_bytes, buf, buf_size, NULL, "Lade Raw-Image", filename);
    fclose(fp);
    _ffree(buf);
    if (res != 0) {
        return res;
    }

    *geo = *detected;
    return 0;
}


