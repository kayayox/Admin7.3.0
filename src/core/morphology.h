#ifndef MORPHOLOGY_H
#define MORPHOLOGY_H

#include <stdbool.h>
#include "word.h"
#include "../nlp/corpus_stats.h"

bool is_noun(const char* palabra);
bool is_verb(const char* palabra);
bool is_adjective(const char* palabra);
bool is_adverb(const char* palabra);
bool is_conjugated_verb(const char* palabra);
bool is_common_noun(const char* palabra);
bool is_common_adjective(const char* palabra);
bool is_irregular_verb(const char* palabra);

bool is_plural(const char* palabra);
Genero detect_gender(const char* palabra);
Tiempo detect_tense(const char* palabra);
Persona detect_person(const char* palabra);
Grado detect_adjective_degree(const char* palabra);

const char* tipo_a_texto(TipoPalabra tipo);
const char* tiempo_a_texto(Tiempo tiempo);
const char* genero_a_texto(Genero gen);
const char* persona_a_texto(Persona per);
const char* grado_a_texto(Grado grado);

// funciones para el clasificador estadístico
int ends_with(const char* palabra, const char* sufijo);  // ahora pública
TipoPalabra guess_initial_tag(const char* palabra);      // etiqueta inicial basada en reglas
float get_suffix_prob(const char* palabra, TipoPalabra tag); // probabilidad P(tag | sufijo)
TipoPalabra guess_by_embedding(const char* palabra);      // usando FastText (si disponible)

#endif
