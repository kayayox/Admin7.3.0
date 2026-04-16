#include "pattern.h"
#include <string.h>
#include <stdlib.h>

TipoPatron clasificar_oracion(Bloque* bloques, int num_bloques) {
    if (!bloques || num_bloques == 0) return SENTENCIAS;
    int tiene_negacion = 0;
    int tiene_pregunta = 0;
    for (int i = 0; i < num_bloques; i++) {
        const char* word = bloques[i].block;
        if (strcmp(word, "no") == 0 || strcmp(word, "nunca") == 0 ||
            strcmp(word, "jamás") == 0 || strcmp(word, "tampoco") == 0)
            tiene_negacion = 1;
        if (strcmp(word, "¿") == 0 || strcmp(word, "?") == 0 ||
            strcmp(word, "qué") == 0 || strcmp(word, "cuál") == 0 ||
            strcmp(word, "cómo") == 0 || strcmp(word, "cuándo") == 0 ||
            strcmp(word, "dónde") == 0 || strcmp(word, "por qué") == 0)
            tiene_pregunta = 1;
    }
    if (tiene_pregunta && num_bloques > 3) return PREGUNTA_COMP;
    if (tiene_pregunta) return PREGUNTA_SIMP;
    if (tiene_negacion && num_bloques > 3) return NEGACION_COMP;
    if (tiene_negacion) return NEGACION_SIMP;
    if (num_bloques > 3) return AFIRMACION_COMP;
    return AFIRMACION_SIMP;
}

Patron* patron_from_oracion(Bloque* bloques, int num_bloques) {
    Patron* p = (Patron*)malloc(sizeof(Patron));
    p->tipo = clasificar_oracion(bloques, num_bloques);
    int len = num_bloques;
    if (len > MAX_PATRON_LEN) len = MAX_PATRON_LEN;
    for (int i = 0; i < len; i++)
        p->secuencia[i] = bloques[i].typo_b;
    for (int i = len; i < MAX_PATRON_LEN; i++)
        p->secuencia[i] = -1;
    return p;
}

void patron_free(Patron* p) {
    free(p);
}
