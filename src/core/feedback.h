#ifndef FEEDBACK_H
#define FEEDBACK_H

#include "word.h"

void word_feedback_correction(Word* w);
void word_update_confidence(Word* w, bool acierto);
float word_get_confidence(const char* palabra, TipoPalabra tipo);

// función para actualizar estadísticas globales tras corrección
void feedback_update_global_stats(const char* word, TipoPalabra old_tag, TipoPalabra new_tag,
                                  const char* prev_word, TipoPalabra prev_tag);

#endif
