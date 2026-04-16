#include "variant.h"
#include "utf8_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdbool.h>

static bool is_date_format(const char* str, int* year, int* month, int* day) {
    int y, m, d;
    // YYYY-MM-DD
    if (sscanf(str, "%d-%d-%d", &y, &m, &d) == 3) {
        if (y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
            *year = y; *month = m; *day = d;
            return true;
        }
    }
    // DD/MM/YYYY
    if (sscanf(str, "%d/%d/%d", &d, &m, &y) == 3) {
        if (y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
            *year = y; *month = m; *day = d;
            return true;
        }
    }
    // YYYY/MM/DD
    if (sscanf(str, "%d/%d/%d", &y, &m, &d) == 3) {
        if (y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
            *year = y; *month = m; *day = d;
            return true;
        }
    }
    // DD.MM.YYYY
    if (sscanf(str, "%d.%d.%d", &d, &m, &y) == 3) {
        if (y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
            *year = y; *month = m; *day = d;
            return true;
        }
    }
    return false;
}

void recognize(Variant* variant, const char* input) {
    if (!variant || !input) {
        if (variant) variant->type = TYPE_UNKNOWN;
        return;
    }
    size_t len_i=strlen(input);
    char buffer[MAX_DATA+1];
    strncpy(buffer,input, MAX_DATA);
    buffer[MAX_DATA] = '\0';
    for(size_t i=0;i<len_i;i++){
        if(buffer[i]=='.')buffer[i]=',';
    }
    char* endPtr;
    long long llval = strtoll(buffer, &endPtr, 10);
    if (*endPtr == '\0') {
        if (llval >= INT_MIN && llval <= INT_MAX) {
            variant->type = TYPE_INT;
            variant->value.intValue = (int)llval;
        } else if (llval >= LONG_MIN && llval <= LONG_MAX) {
            variant->type = TYPE_LONG;
            variant->value.longValue = (long)llval;
        } else {
            variant->type = TYPE_LONG_LONG;
            variant->value.longLongValue = llval;
        }
        return;
    }

    float fval = strtof(buffer, &endPtr);
    if (*endPtr == '\0') {
        variant->type = TYPE_FLOAT;
        variant->value.floatValue = fval;
        return;
    }

    double dval = strtod(buffer, &endPtr);
    if (*endPtr == '\0') {
        variant->type = TYPE_DOUBLE;
        variant->value.doubleValue = dval;
        return;
    }

    // Comprobar si es fecha
    int year, month, day;
    if (is_date_format(buffer, &year, &month, &day)) {
        variant->type = TYPE_DATE;
        variant->value.dateValue.year = year;
        variant->value.dateValue.month = month;
        variant->value.dateValue.day = day;
        return;
    }

    if (strlen(buffer) == 1) {
        variant->type = TYPE_CHAR;
        variant->value.charValue = buffer[0];
        return;
    }

    int tiene_letra = 0;
    for (size_t i = 0; buffer[i]; ) {
        size_t consumed;
        if (utf8_isalpha(buffer + i, &consumed)) {
            tiene_letra = 1;
            break;
        }
        i += consumed > 0 ? consumed : 1;
    }
    if (tiene_letra) {
        variant->type = TYPE_STRING;
        for(size_t i=0;i<WORD_LENGTH;i++)variant->value.stringValue[i]='\0';
        strncpy(variant->value.stringValue, buffer, WORD_LENGTH);
        variant->value.stringValue[WORD_LENGTH] = '\0';
    } else {
        variant->type = TYPE_UNKNOWN;
        for(size_t i=0;i<WORD_LENGTH;i++)variant->value.stringValue[i]='\0';
        strncpy(variant->value.stringValue, buffer, WORD_LENGTH);
        variant->value.stringValue[WORD_LENGTH] = '\0';
    }
}

void variant_print(Variant* variant) {
    if (!variant) {
        printf("Variant NULL\n");
        return;
    }
    switch(variant->type) {
        case TYPE_INT:       printf("Entero: %d\n", variant->value.intValue); break;
        case TYPE_FLOAT:     printf("Flotante: %f\n", variant->value.floatValue); break;
        case TYPE_DOUBLE:    printf("Doble: %lf\n", variant->value.doubleValue); break;
        case TYPE_LONG:      printf("Long: %ld\n", variant->value.longValue); break;
        case TYPE_LONG_LONG: printf("Long Long: %lld\n", variant->value.longLongValue); break;
        case TYPE_CHAR:      printf("Carácter: '%c'\n", variant->value.charValue); break;
        case TYPE_STRING:    printf("Cadena: \"%s\"\n", variant->value.stringValue); break;
        case TYPE_DATE:      printf("Fecha: %04d-%02d-%02d\n",
                               variant->value.dateValue.year,
                               variant->value.dateValue.month,
                               variant->value.dateValue.day); break;
        default:             printf("Tipo desconocido\n");
    }
}

bool variant_compare(Variant* var1, Variant* var2) {
    if (!var1 || !var2) return false;
    if (var1->type != var2->type) return false;
    switch(var1->type) {
        case TYPE_INT:       return var1->value.intValue == var2->value.intValue;
        case TYPE_FLOAT:     return fabsf(var1->value.floatValue - var2->value.floatValue) < 1e-6f;
        case TYPE_DOUBLE:    return fabs(var1->value.doubleValue - var2->value.doubleValue) < 1e-9;
        case TYPE_LONG:      return var1->value.longValue == var2->value.longValue;
        case TYPE_LONG_LONG: return var1->value.longLongValue == var2->value.longLongValue;
        case TYPE_CHAR:      return var1->value.charValue == var2->value.charValue;
        case TYPE_STRING:    return strcmp(var1->value.stringValue, var2->value.stringValue) == 0;
        case TYPE_DATE:      return var1->value.dateValue.year == var2->value.dateValue.year &&
                                     var1->value.dateValue.month == var2->value.dateValue.month &&
                                     var1->value.dateValue.day == var2->value.dateValue.day;
        default:             return false;
    }
}
