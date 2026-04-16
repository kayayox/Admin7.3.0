#include "utf8_utils.h"
#include <string.h>
#include <ctype.h>

static const struct {
    const char* upper;
    const char* lower;
} accent_map[] = {
    {"Á", "á"}, {"É", "é"}, {"Í", "í"}, {"Ó", "ó"}, {"Ú", "ú"},
    {"Ü", "ü"}, {"Ñ", "ñ"}, {"Ç", "ç"}, {"À", "à"}, {"È", "è"},
    {"Ì", "ì"}, {"Ò", "ò"}, {"Ù", "ù"}, {NULL, NULL}
};

static const char* to_lower_utf8(const char* ch) {
    static char buffer[5];
    buffer[0] = '\0';
    unsigned char c0 = (unsigned char)ch[0];
    if (c0 < 0x80) {
        buffer[0] = tolower(c0);
        buffer[1] = '\0';
        return buffer;
    }
    for (int i = 0; accent_map[i].upper; i++) {
        if (strncmp(ch, accent_map[i].upper, strlen(accent_map[i].upper)) == 0) {
            strcpy(buffer, accent_map[i].lower);
            return buffer;
        }
    }
    // No es una letra acentuada conocida, devolver tal cual
    buffer[0] = ch[0];
    buffer[1] = ch[1];
    buffer[2] = ch[2];
    buffer[3] = ch[3];
    buffer[4] = '\0';
    return buffer;
}

char* utf8_strlwr(char* str) {
    char* p = str;
    char temp[5];
    while (*p) {
        int len = 0;
        unsigned char c = (unsigned char)*p;
        if (c < 0x80) {
            *p = tolower(c);
            p++;
        } else if ((c & 0xE0) == 0xC0) {
            len = 2;
        } else if ((c & 0xF0) == 0xE0) {
            len = 3;
        } else if ((c & 0xF8) == 0xF0) {
            len = 4;
        }
        if (len > 0) {
            char orig[5];
            strncpy(orig, p, len);
            orig[len] = '\0';
            const char* lower = to_lower_utf8(orig);
            strncpy(p, lower, strlen(lower));
            p += len;
        } else {
            p++;
        }
    }
    return str;
}

int utf8_isalpha(const char* str, size_t* consumed) {
    unsigned char c = (unsigned char)*str;
    if (c < 0x80) {
        *consumed = 1;
        return isalpha(c);
    }
    int len = 0;
    if ((c & 0xE0) == 0xC0) len = 2;
    else if ((c & 0xF0) == 0xE0) len = 3;
    else if ((c & 0xF8) == 0xF0) len = 4;
    else return 0;
    *consumed = len;
    char buf[5];
    strncpy(buf, str, len);
    buf[len] = '\0';
    for (int i = 0; accent_map[i].upper; i++) {
        if (strcmp(buf, accent_map[i].upper) == 0 || strcmp(buf, accent_map[i].lower) == 0)
            return 1;
    }
    return 0;
}

int utf8_tolower(const char* ch, char* out) {
    unsigned char c = (unsigned char)*ch;
    if (c < 0x80) {
        out[0] = tolower(c);
        out[1] = '\0';
        return 1;
    }
    int len = 0;
    if ((c & 0xE0) == 0xC0) len = 2;
    else if ((c & 0xF0) == 0xE0) len = 3;
    else if ((c & 0xF8) == 0xF0) len = 4;
    if (len == 0) {
        out[0] = ch[0];
        out[1] = '\0';
        return 1;
    }
    char buf[5];
    strncpy(buf, ch, len);
    buf[len] = '\0';
    const char* lower = to_lower_utf8(buf);
    strcpy(out, lower);
    return (int)strlen(lower);
}

void utf8_normalize(const char* src, char* dest, int remove_accents) {
    strcpy(dest, src);
    utf8_strlwr(dest);
    // Opcional: eliminar acentos (no implementado aquí)
}
