#include "hmm_tagger.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

extern "C" {

TipoPalabra* viterbi_tag_sentence(const char** tokens, int num_tokens, const CorpusStats* stats) {
    int T = num_tokens;
    int N = MAX_TAGS;
    float** viterbi = (float**)malloc(T * sizeof(float*));
    int** backpointer = (int**)malloc(T * sizeof(int*));
    for (int i = 0; i < T; i++) {
        viterbi[i] = (float*)malloc(N * sizeof(float));
        backpointer[i] = (int*)malloc(N * sizeof(int));
    }

    // Inicialización
    for (int s = 0; s < N; s++) {
        float em = stats_get_emission(stats, tokens[0], (TipoPalabra)s);
        viterbi[0][s] = stats_get_prior(stats, (TipoPalabra)s) * em;
        backpointer[0][s] = -1;
    }

    // Recursión
    for (int t = 1; t < T; t++) {
        for (int s = 0; s < N; s++) {
            float em = stats_get_emission(stats, tokens[t], (TipoPalabra)s);
            float max_prob = -1.0;
            int best_prev = -1;
            for (int prev = 0; prev < N; prev++) {
                float trans = stats_get_transition(stats, (TipoPalabra)prev, (TipoPalabra)s);
                float prob = viterbi[t-1][prev] * trans * em;
                if (prob > max_prob) {
                    max_prob = prob;
                    best_prev = prev;
                }
            }
            viterbi[t][s] = max_prob;
            backpointer[t][s] = best_prev;
        }
    }

    // Terminación
    float max_final = -1.0;
    int best_last = 0;
    for (int s = 0; s < N; s++) {
        if (viterbi[T-1][s] > max_final) {
            max_final = viterbi[T-1][s];
            best_last = s;
        }
    }

    // Backtrack
    TipoPalabra* tags = (TipoPalabra*)malloc(T * sizeof(TipoPalabra));
    tags[T-1] = (TipoPalabra)best_last;
    for (int t = T-2; t >= 0; t--) {
        tags[t] = (TipoPalabra)backpointer[t+1][tags[t+1]];
    }

    // Liberar memoria
    for (int i = 0; i < T; i++) {
        free(viterbi[i]);
        free(backpointer[i]);
    }
    free(viterbi);
    free(backpointer);

    return tags;
}

void viterbi_tag_with_confidence(const char** tokens, int num_tokens, const CorpusStats* stats,
                                 TipoPalabra* out_tags, float* out_confidences) {
    int T = num_tokens;
    int N = MAX_TAGS;

    // Usar log-probabilities para evitar underflow (valores cercanos a 0)
    float** viterbi = (float**)malloc(T * sizeof(float*));
    int** backpointer = (int**)malloc(T * sizeof(int*));
    for (int i = 0; i < T; i++) {
        viterbi[i] = (float*)malloc(N * sizeof(float));
        backpointer[i] = (int*)malloc(N * sizeof(int));
    }

    // 1. Inicialización (Paso t=0)
    for (int s = 0; s < N; s++) {
        float prior = stats_get_prior(stats, (TipoPalabra)s);
        float em = stats_get_emission(stats, tokens[0], (TipoPalabra)s);
        // Sumamos logaritmos en lugar de multiplicar
        viterbi[0][s] = logf(prior + 1e-10f) + logf(em + 1e-10f);
        backpointer[0][s] = -1;
    }

    // 2. Recursión (Pasos t=1 a T-1)
    for (int t = 1; t < T; t++) {
        for (int s = 0; s < N; s++) {
            float em = logf(stats_get_emission(stats, tokens[t], (TipoPalabra)s) + 1e-10f);
            float max_log_prob = -FLT_MAX;
            int best_prev = 0;

            for (int prev = 0; prev < N; prev++) {
                float trans = logf(stats_get_transition(stats, (TipoPalabra)prev, (TipoPalabra)s) + 1e-10f);
                float prob = viterbi[t-1][prev] + trans + em;

                if (prob > max_log_prob) {
                    max_log_prob = prob;
                    best_prev = prev;
                }
            }
            viterbi[t][s] = max_log_prob;
            backpointer[t][s] = best_prev;
        }
    }

    // 3. Terminación
    float max_final = -FLT_MAX;
    int best_last = 0;
    for (int s = 0; s < N; s++) {
        if (viterbi[T-1][s] > max_final) {
            max_final = viterbi[T-1][s];
            best_last = s;
        }
    }
    out_tags[T-1] = (TipoPalabra)best_last;

    // 4. Backtrack (Reconstrucción del camino)
    for (int t = T - 2; t >= 0; t--) {
        out_tags[t] = (TipoPalabra)backpointer[t+1][out_tags[t+1]];
    }

    // 5. Cálculo de Confianza Normalizada
    // En lugar de devolver el logaritmo bruto, calculamos una confianza
    // basada en la probabilidad de la emisión individual para esa palabra.
    for (int t = 0; t < T; t++) {
        out_confidences[t] = stats_get_emission(stats, tokens[t], out_tags[t]);
    }
    // Liberar memoria
    for (int i = 0; i < T; i++) {
        free(viterbi[i]);
        free(backpointer[i]);
    }
    free(viterbi);
    free(backpointer);
}

} // extern "C"
