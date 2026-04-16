#ifndef DB_SENTENCE_H
#define DB_SENTENCE_H

#include "../core/word.h"

typedef struct Bloque {
    char block[WORD_LENGTH];
    TipoPalabra typo_b;
} Bloque;

typedef struct Oracion {
    int id;
    Bloque b[MAX_BLOQUES];
    Tiempo tim;
    Bloque clave;
    float frecuencia;
    int num_bloques;
} Oracion;

// Construye una Oracion a partir de un arreglo de palabras
Oracion* db_oracion_from_words(Word* words, int num_words);

// Guarda una oración en BD y retorna su ID
int db_oracion_save(Oracion* o);

// Carga una oración por ID
Oracion* db_oracion_load_by_id(int id);

// Carga una oración por clave (sustantivo o verbo principal)
Oracion* db_oracion_load_by_key(const char* clave, TipoPalabra tipo);

// Libera memoria de una Oracion
void db_oracion_free(Oracion* o);

#endif
