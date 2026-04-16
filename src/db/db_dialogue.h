#ifndef DB_DIALOGUE_H
#define DB_DIALOGUE_H

#include "../core/classifier.h"
#include "../dialogue/pattern.h"
#include "../dialogue/dialogue.h"
#include <stdbool.h>

void db_dialogue_save(int premisa_id, int hipotesis_id, TipoPatron patron, float creatividad);
void db_feedback_register(const char* palabra, TipoPalabra propuesto, TipoPalabra correcto, int acierto);
char** db_build_corpus(int* out_len);
DialogueHistory* db_dialogue_load_history(void);

#endif
