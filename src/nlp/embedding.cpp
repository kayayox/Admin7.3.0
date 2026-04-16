#include "embedding.h"
#include <fasttext/fasttext.h>
#include <fasttext/vector.h>
#include <memory>
#include <string>
#include <cstring>

static std::shared_ptr<fasttext::FastText> ft;

extern "C" {
void emb_init(const char* model_path) {
    ft = std::make_shared<fasttext::FastText>();
    ft->loadModel(model_path);
}

void emb_free() {
    ft.reset();
}

float emb_similarity(const char* w1, const char* w2) {
    if (!ft) return 0.0f;
    int64_t dim = ft->getDimension();
    fasttext::Vector vec1(dim), vec2(dim);
    ft->getWordVector(vec1, std::string(w1));
    ft->getWordVector(vec2, std::string(w2));
    float dot = 0.0f, n1 = 0.0f, n2 = 0.0f;
    for (int64_t i = 0; i < dim; ++i) {
        dot += vec1[i] * vec2[i];
        n1 += vec1[i] * vec1[i];
        n2 += vec2[i] * vec2[i];
    }
    if (n1 == 0.0f || n2 == 0.0f) return 0.0f;
    return dot / (std::sqrt(n1) * std::sqrt(n2));
}

TipoPalabra emb_infer_tag(const char* word, const CorpusStats* stats) {
    if (!ft) return INDEFINIDO;
    // Implementación básica: comparar con palabras semilla de cada categoría
    // Por simplicidad, devolvemos INDEFINIDO. Se puede ampliar.
    (void)stats;
    return INDEFINIDO;
}
} // extern "C"
