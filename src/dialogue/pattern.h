#ifndef PATTERN_H
#define PATTERN_H

#include "../../config.h"
#include "../core/word.h"
#include "../db/db_sentence.h"

typedef enum {
    AFIRMACION_SIMP = 0,
    AFIRMACION_COMP,
    NEGACION_SIMP,
    NEGACION_COMP,
    PREGUNTA_SIMP,
    PREGUNTA_COMP,
    MIXTO,
    SENTENCIAS
} TipoPatron;

typedef struct {
    int secuencia[MAX_PATRON_LEN];
    TipoPatron tipo;
} Patron;

// Lista enlazada de patrones
typedef struct PatronList {
    Patron* patron;
    struct PatronList* sig;
} PatronList;

Patron* patron_from_oracion(Bloque* bloques, int num_bloques);
void patron_free(Patron* p);
TipoPatron clasificar_oracion(Bloque* bloques, int num_bloques);

// Persistencia de patrones (implementada en db_pattern.c)
void db_pattern_save(Patron* p);
PatronList* db_pattern_load_all(void);
Patron* db_pattern_find_match_copy(TipoPalabra* secuencia, int len, float* out_similitud);
void db_pattern_list_free(PatronList* list);

#endif
