#include "word.h"
#include "classifier.h"
#include "feedback.h"
#include "../db/db_word.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

Word* word_create(const char* palabra) {
    if (!palabra) return NULL;
    Word* w = (Word*)malloc(sizeof(Word));
    if (!w) return NULL;
    strncpy(w->palabra, palabra, WORD_LENGTH - 1);
    w->palabra[WORD_LENGTH - 1] = '\0';
    word_init(w);
    // Se pasa NULL como contexto porque no tenemos información adicional
    word_classify_auto(w, NULL);
    return w;
}

void word_init(Word* w) {
    memset(w->significado, 0, sizeof(w->significado));
    w->num_relacionadas = 0;
    w->num_variantes = 0;
    memset(w->variantes, 0, sizeof(w->variantes));
    memset(w->relacionadas, 0, sizeof(w->relacionadas));
    memset(w->valor_relacion, 0, sizeof(w->valor_relacion));
    w->tipo = INDEFINIDO;
    w->cantidad = NONE;
    w->tiempo = INDETERMINADO;
    w->genero = NEUT;
    w->grado = NON;
    w->persona = NIN;
    w->confianza = 0.0f;
}

void word_free(Word* w) {
    if (w) free(w);
}

void word_show_detail(const Word* w) {
    if (!w) {
        printf("No hay palabra para mostrar\n");
        return;
    }
    printf("\n=== DETALLE DE '%s' ===\n", w->palabra);
    printf("Significado: %s\n", w->significado[0] ? w->significado : "(sin definir)");
    printf("Tipo: %s (confianza: %.0f%%)\n", tipo_a_texto(w->tipo), w->confianza * 100);
    if (w->tipo == VERB) {
        printf("Tiempo: %s\n", tiempo_a_texto(w->tiempo));
        printf("Persona: %s\n", persona_a_texto(w->persona));
        printf("Número: %s\n", (w->cantidad == SING) ? "Singular" : "Plural");
    }
    if (w->tipo == SUST || w->tipo == ADJT) {
        printf("Género: %s\n", genero_a_texto(w->genero));
        printf("Número: %s\n", (w->cantidad == SING) ? "Singular" : "Plural");
    }
    if (w->tipo == ADJT)
        printf("Grado: %s\n", grado_a_texto(w->grado));
    printf("========================\n");
}

bool word_search(Word* w) {
    return db_word_get(w->palabra, w);
}

void word_save(Word* w) {
    db_word_save(w);
}
