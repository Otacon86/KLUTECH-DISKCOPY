#include "../COMMON/KDCOMMON.H"

static u32 crc_table[256];
static int crc_ready = 0;

void Common_InitCRC32(void)
{
    u32 c;
    u16 n, k;

    if (crc_ready) {
        return;
    }
    for (n = 0; n < 256; n++) {
        c = (u32)n;
        for (k = 0; k < 8; k++) {
            if (c & 1UL) {
                c = 0xEDB88320UL ^ (c >> 1);
            } else {
                c = c >> 1;
            }
        }
        crc_table[n] = c;
    }
    crc_ready = 1;
}

u32 Common_UpdateCRC32(u32 crc, const u8 *buf, u16 len)
{
    u16 i;

    for (i = 0; i < len; i++) {
        crc = crc_table[(crc ^ buf[i]) & 0xFFU] ^ (crc >> 8);
    }
    return crc;
}
