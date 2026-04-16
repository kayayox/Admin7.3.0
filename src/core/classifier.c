#include "classifier.h"
#include "morphology.h"
#include "feedback.h"
#include "../db/db_word.h"
#include "../nlp/hmm_tagger.h"
#include "../nlp/embedding.h"
#include "../nlp/corpus_stats.h"
#include <string.h>
#include <stdio.h>

// Inicialización global de estadísticas (una vez)
static CorpusStats g_stats;
static int stats_initialized = 0;

static void ensure_stats() {
    if (!stats_initialized) {
        stats_init(&g_stats);
        stats_initialized = 1;
    }
}

void inic_context(const char* line,ContextInfo* ctx){
    if(!line){
        ctx=NULL;
        return;
    }
    //TokenList* tokens=tokenize(line);

}

void sentence_classify_auto(Word** words, int num_words, const ContextInfo* ctx) {
    if (num_words == 0) return;
    ensure_stats();

    // Extraer tokens (strings) de los objetos Word
    const char** tokens = (const char**)malloc(num_words * sizeof(const char*));
    for (int i = 0; i < num_words; i++) {
        tokens[i] = words[i]->palabra;
    }

    // Obtener secuencia de etiquetas mediante Viterbi
    TipoPalabra* tags = viterbi_tag_sentence(tokens, num_words, &g_stats);

    // Actualizar cada Word con la etiqueta obtenida
    for (int i = 0; i < num_words; i++) {
        Word* w = words[i];
        if(tags[i]==PRON){
            tags[i]=guess_initial_tag(w->palabra);
        }
        if(w->tipo!=NUM ||  w->tipo!=DATE)w->tipo = tags[i];
        if (words[i]->tipo == INDEFINIDO && tags[i]==INDEFINIDO) {
            words[i]->confianza = 0.1f;
        }
        else if(words[i]->tipo != INDEFINIDO && tags[i]==words[i]->tipo){
            words[i]->confianza = 0.7f;
        }
        else if(words[i]->tipo != INDEFINIDO && tags[i]!=words[i]->tipo){
            words[i]->confianza=0.4f;
        }
        // Si el sistema dice que es SUST pero la confianza es dudosa y es OOV
        if (words[i]->confianza < CONFIANZA_MEDIA) {
            // Intentar desambiguar por embedding como última opción
            TipoPalabra emb_tag = emb_infer_tag(words[i]->palabra, &g_stats);
            if (emb_tag != INDEFINIDO || emb_tag != tags[i]) {
                // Si el embedding sugiere otra cosa, la incertidumbre es real
                words[i]->confianza *= 0.8f;
            }
        }
        // Rellenar atributos morfológicos según el tipo
        switch (w->tipo) {
            case VERB:
                w->tiempo = detect_tense(w->palabra);
                w->persona = detect_person(w->palabra);
                w->cantidad = (ends_with(w->palabra, "n") || ends_with(w->palabra, "mos")) ? PLUR : SING;
                break;
            case SUST:
            case ADJT:
                w->cantidad = is_plural(w->palabra) ? PLUR : SING;
                w->genero = detect_gender(w->palabra);
                if (w->tipo == ADJT) w->grado = detect_adjective_degree(w->palabra);
                break;
            case ART:
                w->cantidad = is_plural(w->palabra) ? PLUR : SING;
                break;
            default:
                break;
        }

        // Generar significado por defecto
        word_generate_default_meaning(w, ctx ? ctx->texto_previo : NULL);

        // Si la confianza es baja, pedir feedback (opcional)
        if (w->confianza < CONFIANZA_MEDIA) {
            word_feedback_correction(w);
        }

        // Guardar en BD
        db_word_save(w);
    }

    free(tags);
    free((void*)tokens);
}

// Función legacy: tratar como oración de una palabra
void word_classify_auto(Word* w, const ContextInfo* ctx) {
    Word* words[] = { w };
    sentence_classify_auto(words, 1, ctx);
}

void word_generate_default_meaning(Word* w, const char* contexto) {
    const char* tipo_str = tipo_a_texto(w->tipo);
    if (contexto && strlen(contexto) > 0) {
        char ctx[100];
        strncpy(ctx, contexto, 99);
        ctx[99] = '\0';
        snprintf(w->significado, sizeof(w->significado),
                 "%s: '%s' (detectado automáticamente en: \"%s\")", tipo_str, w->palabra, ctx);
    } else {
        snprintf(w->significado, sizeof(w->significado),
                 "%s: '%s' (clasificación automática)", tipo_str, w->palabra);
    }
}
