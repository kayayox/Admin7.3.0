#ifndef DB_WORD_H
#define DB_WORD_H

#include "../core/word.h"
#include <stdbool.h>

bool db_word_get(const char* palabra, Word* destino);
void db_word_save(Word* w);

#endif // DB_WORD_H
