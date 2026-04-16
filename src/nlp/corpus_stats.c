#include "corpus_stats.h"
#include "../core/morphology.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// Declaración anticipada
static void set_default_transitions(CorpusStats* stats);
static void normalize_emissions(CorpusStats* stats);

// Variable global (definición)
CorpusStats g_stats;
static int stats_global_initialized = 0;

void stats_ensure(void) {
    if (!stats_global_initialized) {
        stats_init(&g_stats);
        stats_global_initialized = 1;
    }
}


void stats_init(CorpusStats* stats) {
    memset(stats, 0, sizeof(CorpusStats));
    stats->num_words = 0;

    // Intentar cargar word_freq.txt
    FILE* f = fopen(WORD_FREQ_PATH, "r");
    char word[WORD_LENGTH];
    int freq, idx = 0;
    if (f) {
        while (fscanf(f, "%s %d", word, &freq) == 2 && idx < 2000) {
            strcpy(stats->idx_to_word[idx], word);
            stats->word_to_idx[idx] = idx;
            // Asignar etiqueta inicial usando guess_initial_tag
            TipoPalabra tag = guess_initial_tag(word);
            stats->emission[tag][idx] += 1.0f;
            idx++;
        }
        fclose(f);
    }
    // Establecer prior basado en frecuencias de etiquetas
    float prior_weights[MAX_TAGS] = {0};
    prior_weights[SUST] = 0.35f;
    prior_weights[VERB] = 0.25f;
    prior_weights[ADJT] = 0.20f;
    prior_weights[ADV]  = 0.15f;
    prior_weights[PREP] = 0.15f;
    prior_weights[ART]  = 0.10f;
    prior_weights[PRON] = 0.10f;
    prior_weights[CONJ] = 0.10f;
    // Normalizar
    float sum = 0;
    for (int i=0; i<MAX_TAGS; i++) sum += prior_weights[i];
    for (int i=0; i<MAX_TAGS; i++) stats->prior[i] = prior_weights[i] / sum;

    stats->num_words = idx;

    // Aplicar smoothing y convertir a probabilidades
    normalize_emissions(stats);

    // Inicializar prior con distribución uniforme
    for (int t = 0; t < MAX_TAGS; t++)
        stats->prior[t] = 1.0f / MAX_TAGS;

    // Inicializar transiciones
    set_default_transitions(stats);
}

float stats_get_emission(const CorpusStats* stats, const char* word, TipoPalabra tag) {
    int idx = -1;
    for (int i = 0; i < stats->num_words; i++) {
        if (strcmp(stats->idx_to_word[i], word) == 0) {
            idx = i;
            break;
        }
    }
    if (idx >= 0 && idx < 2001)
        return stats->emission[tag][idx];
    else
        return SMOOTHING_ALPHA;
}

static void normalize_emissions(CorpusStats* stats) {
    for (int t = 0; t < MAX_TAGS; t++) {
        float total = 0.0f;
        for (int i = 0; i < stats->num_words; i++)
            total += stats->emission[t][i];
        if (total == 0.0f) total = 1.0f;
        for (int i = 0; i < stats->num_words; i++)
            stats->emission[t][i] = (stats->emission[t][i] + SMOOTHING_ALPHA) / (total + SMOOTHING_ALPHA * MAX_TAGS);
    }
}

static void set_default_transitions(CorpusStats* stats) {
    // Inicializar con valores bajos
    for (int i = 0; i < MAX_TAGS; i++)
        for (int j = 0; j < MAX_TAGS; j++)
            stats->transition[i][j] = 0.01f;

    // Transiciones típicas del español (valores empíricos)
    stats->transition[ART][SUST] = 0.6f;
    stats->transition[ART][ADJT] = 0.2f;
    stats->transition[ADJT][SUST] = 0.5f;
    stats->transition[SUST][VERB] = 0.4f;
    stats->transition[PRON][VERB] = 0.5f;
    stats->transition[VERB][ADV] = 0.3f;
    stats->transition[VERB][SUST] = 0.2f;
    stats->transition[PREP][ART] = 0.4f;
    stats->transition[PREP][PRON] = 0.3f;

    // Normalizar cada fila
    for (int i = 0; i < MAX_TAGS; i++) {
        float sum = 0.0f;
        for (int j = 0; j < MAX_TAGS; j++)
            sum += stats->transition[i][j];
        if (sum > 0) {
            for (int j = 0; j < MAX_TAGS; j++)
                stats->transition[i][j] /= sum;
        }
    }
}


float stats_get_transition(const CorpusStats* stats, TipoPalabra from, TipoPalabra to) {
    return stats->transition[from][to];
}

float stats_get_prior(const CorpusStats* stats, TipoPalabra tag) {
    return stats->prior[tag];
}

void stats_update_from_correction(CorpusStats* stats, const char* word, TipoPalabra tag,
                                   const char* prev_word, TipoPalabra prev_tag) {
    // Buscar o agregar palabra
    int idx = -1;
    for (int i = 0; i < stats->num_words; i++) {
        if (strcmp(stats->idx_to_word[i], word) == 0) {
            idx = i;
            break;
        }
    }
    if (idx == -1 && stats->num_words < 2000) {
        idx = stats->num_words;
        strcpy(stats->idx_to_word[idx], word);
        stats->word_to_idx[idx] = idx;
        stats->num_words++;
        for (int t = 0; t < MAX_TAGS; t++)
            stats->emission[t][idx] = SMOOTHING_ALPHA;
    }
    if (idx >= 0) {
        // Incrementar contador real (sin suavizar aquí)
        stats->emission[tag][idx] += 1.0f;
        // Renormalizar solo esa fila (opcional, podría hacerse periódicamente)
    }

    if (prev_word != NULL) {
        stats->transition[prev_tag][tag] += 1.0f;
        float sum = 0.0f;
        for (int i = 0; i < MAX_TAGS; i++)
            sum += stats->transition[prev_tag][i];
        if (sum > 0) {
            for (int i = 0; i < MAX_TAGS; i++)
                stats->transition[prev_tag][i] /= sum;
        }
    }
}
