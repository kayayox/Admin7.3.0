#ifndef EMBEDDING_H
#define EMBEDDING_H

#include "../core/word.h"
#include "corpus_stats.h"

#ifdef __cplusplus
extern "C" {
#endif

// Inicializar modelo FastText (ruta al archivo .bin)
void emb_init(const char* model_path);
void emb_free();
// Devuelve similitud coseno entre dos palabras (0..1)
float emb_similarity(const char* word1, const char* word2);
// Obtiene la categoría más probable por similitud con palabras conocidas
TipoPalabra emb_infer_tag(const char* word, const CorpusStats* stats);

void emb_free(void);

#ifdef __cplusplus
}
#endif

#endif
