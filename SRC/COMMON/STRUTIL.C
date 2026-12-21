#include "../COMMON/KDCOMMON.H"
#include <string.h>

char Common_ToUpperCh(char c)
{
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }
    return c;
}

int Common_EndsWithICase(const char *str, const char *suffix)
{
    size_t slen, xlen, i;

    slen = strlen(str);
    xlen = strlen(suffix);
    if (slen < xlen) {
        return 0;
    }
    for (i = 0; i < xlen; i++) {
        if (Common_ToUpperCh(str[slen - xlen + i]) != Common_ToUpperCh(suffix[i])) {
            return 0;
        }
    }
    return 1;
}

void Common_EnsureM86Extension(char *fname, int buf_size)
{
    int i, last_sep, has_dot, len;

    len = (int)strlen(fname);
    last_sep = -1;
    has_dot = 0;

    for (i = 0; i < len; i++) {
        if (fname[i] == '\\' || fname[i] == '/' || fname[i] == ':') {
            last_sep = i;
        }
    }
    for (i = last_sep + 1; i < len; i++) {
        if (fname[i] == '.') {
            has_dot = 1;
            break;
        }
    }
    if (!has_dot && (len + 4) < buf_size) {
        strcat(fname, ".M86");
    }
}
