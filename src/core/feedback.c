#include "feedback.h"
#include "morphology.h"
#include "../db/db_word.h"
#include "../db/db_dialogue.h"
#include "../nlp/corpus_stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#ifndef CONFIANZA_MEDIA
#define CONFIANZA_MEDIA 0.5f
#endif

// Referencia a las estadísticas globales (definida en corpus_stats.c)
extern CorpusStats g_stats;
extern void stats_ensure(void);

void word_feedback_correction(Word* w) {
    char buffer[16];
    printf("\n[El sistema no está seguro de la palabra '%s']\n", w->palabra);
    printf("Clasificación actual: %s (confianza %.0f%%)\n", tipo_a_texto(w->tipo), w->confianza * 100);
    printf("¿Es correcta? (s/n): ");
    fflush(stdout);
    if (!fgets(buffer, sizeof(buffer), stdin)) return;
    char respuesta = tolower(buffer[0]);

    if (respuesta == 's') {
        word_update_confidence(w, true);
        printf("¡Gracias! La confianza ha aumentado.\n");
        // Registrar acierto en estadísticas
        feedback_update_global_stats(w->palabra, w->tipo, w->tipo, NULL, INDEFINIDO);
    } else {
        printf("Indique el tipo correcto:\n");
        printf("1. Sustantivo  2. Verbo  3. Adjetivo  4. Adverbio  5. Preposición\n");
        printf("6. Conjunción  7. Artículo  8. Pronombre  9. Otro\n");
        if (!fgets(buffer, sizeof(buffer), stdin)) return;
        int opt = atoi(buffer);
        TipoPalabra nuevo_tipo = INDEFINIDO;
        switch(opt) {
            case 1: nuevo_tipo = SUST; break;
            case 2: nuevo_tipo = VERB; break;
            case 3: nuevo_tipo = ADJT; break;
            case 4: nuevo_tipo = ADV; break;
            case 5: nuevo_tipo = PREP; break;
            case 6: nuevo_tipo = CONJ; break;
            case 7: nuevo_tipo = ART; break;
            case 8: nuevo_tipo = PRON; break;
            default: nuevo_tipo = INDEFINIDO;
        }
        if (nuevo_tipo != INDEFINIDO) {
            TipoPalabra old_tag = w->tipo;
            w->tipo = nuevo_tipo;
            word_update_confidence(w, false);
            snprintf(w->significado, sizeof(w->significado), "Corregido por usuario a %s", tipo_a_texto(nuevo_tipo));
            db_word_save(w);
            printf("Corrección guardada. Aprendiendo...\n");
            stats_ensure();
            // Registrar corrección en estadísticas globales
            feedback_update_global_stats(w->palabra, old_tag, nuevo_tipo, NULL, INDEFINIDO);
        }
    }
    db_feedback_register(w->palabra, w->tipo, w->tipo, (respuesta == 's') ? 1 : 0);
}

void word_update_confidence(Word* w, bool acierto) {
    if (acierto) {
        w->confianza += (1.0f - w->confianza) * 0.3f;
    } else {
        w->confianza += 0.35f;
    }
    if (w->confianza > 0.99f) w->confianza = 0.99f;
    if (w->confianza < 0.1f) w->confianza = 0.1f;
    db_word_save(w);
}

float word_get_confidence(const char* palabra, TipoPalabra tipo) {
    Word temp;
    strcpy(temp.palabra, palabra);
    if (db_word_get(palabra, &temp)) {
        return temp.confianza;
    }
    return 0.0f;
}

void feedback_update_global_stats(const char* word, TipoPalabra old_tag, TipoPalabra new_tag,
                                  const char* prev_word, TipoPalabra prev_tag) {
    // Actualiza las estadísticas de emisión y transición
    stats_update_from_correction(&g_stats, word, new_tag, prev_word, prev_tag);
}
