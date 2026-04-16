#ifndef DB_PATTERN_H
#define DB_PATTERN_H

#include "../dialogue/pattern.h"

void db_pattern_save(Patron* p);
PatronList* db_pattern_load_all(void);
Patron* db_pattern_find_match_copy(TipoPalabra* secuencia, int len, float* out_similitud);
void db_pattern_list_free(PatronList* list);

#endif
