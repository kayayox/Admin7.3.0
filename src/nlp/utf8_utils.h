#ifndef UTF8_UTILS_H
#define UTF8_UTILS_H

#include <stddef.h>

char* utf8_strlwr(char* str);
int utf8_isalpha(const char* str, size_t* consumed);
int utf8_tolower(const char* ch, char* out);
void utf8_normalize(const char* src, char* dest, int remove_accents);

#endif
