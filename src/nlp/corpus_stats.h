#ifndef CORPUS_STATS_H
#define CORPUS_STATS_H

#include "../core/word.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TAGS 20
#define SMOOTHING_ALPHA 0.001f

typedef struct {
    float emission[MAX_TAGS][2001];  // [tag][word_index] (solo top 2000 palabras)
    float transition[MAX_TAGS][MAX_TAGS];
    float prior[MAX_TAGS];
    int word_to_idx[2001];
    char idx_to_word[2001][WORD_LENGTH];
    int num_words;
} CorpusStats;

// Inicializar desde listas de frecuencia y feedback acumulado
void stats_init(CorpusStats* stats);

void stats_ensure(void);
// Actualizar después de cada corrección confirmada
void stats_update_from_correction(CorpusStats* stats, const char* word,
                            TipoPalabra tag, const char* prev_word, TipoPalabra prev_tag);
// Obtener probabilidad de emisión (con smoothing)
float stats_get_emission(const CorpusStats* stats, const char* word, TipoPalabra tag);
// Obtener probabilidad de transición
float stats_get_transition(const CorpusStats* stats, TipoPalabra from, TipoPalabra to);
// Obtener prior de etiqueta (inicio de oración)
float stats_get_prior(const CorpusStats* stats, TipoPalabra tag);

#endif
