#include <stdio.h>
#include "../COMMON/KDCOMMON.H"

static const GEOMETRY GEOMETRIES[] = {
    { "360 KB (5.25 DD)",  40, 2,  9,  368640UL },
    { "720 KB (3.5 DD)",   80, 2,  9,  737280UL },
    { "1.2 MB (5.25 HD)",  80, 2, 15, 1228800UL },
    { "1.44 MB (3.5 HD)",  80, 2, 18, 1474560UL },
    { "1.68 MB (DMF)",     80, 2, 21, 1720320UL }
};

const GEOMETRY *Common_Img_DetectBySize(u32 size)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (GEOMETRIES[i].total_bytes == size) {
            return &GEOMETRIES[i];
        }
    }
    return NULL;
}

const GEOMETRY *Common_Geo_GetDefault(void)
{
    /* 1.44 MB (3.5 HD) als Default */
    return &GEOMETRIES[3];
}
