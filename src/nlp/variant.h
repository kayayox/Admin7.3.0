#ifndef VARIANT_H
#define VARIANT_H

#include <stdbool.h>
#include <limits.h>
#include "../../config.h"

typedef enum {
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_DOUBLE,
    TYPE_LONG,
    TYPE_LONG_LONG,
    TYPE_CHAR,
    TYPE_STRING,
    TYPE_DATE,
    TYPE_UNKNOWN
} DataType;

typedef struct {
    int year;
    int month;
    int day;
} DateValue;

typedef union {
    int intValue;
    float floatValue;
    double doubleValue;
    long longValue;
    long long longLongValue;
    char charValue;
    char stringValue[WORD_LENGTH+1];
    DateValue dateValue;
} DataValue;

typedef struct {
    DataType type;
    DataValue value;
} Variant;

void recognize(Variant* variant, const char* input);
void variant_print(Variant* variant);
bool variant_compare(Variant* var1, Variant* var2);

#endif
