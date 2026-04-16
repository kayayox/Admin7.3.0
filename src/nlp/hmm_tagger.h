#ifndef HMM_TAGGER_H
#define HMM_TAGGER_H

#include "../core/word.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "corpus_stats.h"
#include "../core/morphology.h"

// Etiquetar una oración completa (array de strings)
// Devuelve array de TipoPalabra (debe ser liberado con free())
TipoPalabra* viterbi_tag_sentence(const char** tokens, int num_tokens, const CorpusStats* stats);

// Versión que además devuelve las confianzas
void viterbi_tag_with_confidence(const char** tokens, int num_tokens, const CorpusStats* stats,
                                 TipoPalabra* out_tags, float* out_confidences);

#ifdef __cplusplus
}
#endif

#endif
