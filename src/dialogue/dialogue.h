#ifndef DIALOGUE_H
#define DIALOGUE_H

#include "../db/db_sentence.h"
#include "pattern.h"

typedef struct Dialogue {
    Oracion* premisa;
    Oracion* hipotesis;
    Patron* patron;
    float creatividad;
    struct Dialogue* next;
} Dialogue;

typedef struct {
    Dialogue* history;
    unsigned int count;
    float threshold_creativity;
} DialogueHistory;

DialogueHistory* dh_create(void);
void dh_add_dialogue(DialogueHistory* dh, Oracion* premisa, Oracion* hipotesis, Patron* patron, float creatividad);
void dh_free(DialogueHistory* dh);
void dh_save_all(DialogueHistory* dh);
DialogueHistory* dh_load_from_db(void);

Oracion* generate_hypothesis(Oracion* premisa, Patron* patron, const char* keyword);
float compute_creativity(Oracion* premisa, Oracion* hipotesis, Patron* patron);

#endif
