#include "dialogue.h"
#include "../db/db_dialogue.h"
#include "../db/db_sentence.h"
#include "../db/db_pattern.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

DialogueHistory* dh_create(void) {
    DialogueHistory* dh = (DialogueHistory*)malloc(sizeof(DialogueHistory));
    dh->history = NULL;
    dh->count = 0;
    dh->threshold_creativity = 0.5f;
    return dh;
}

static void free_dialogue(Dialogue* d) {
    if (!d) return;
    if (d->premisa) db_oracion_free(d->premisa);
    if (d->hipotesis) db_oracion_free(d->hipotesis);
    if (d->patron) patron_free(d->patron);
    free(d);
}

void dh_free(DialogueHistory* dh) {
    if (!dh) return;
    Dialogue* current = dh->history;
    while (current) {
        Dialogue* next = current->next;
        free_dialogue(current);
        current = next;
    }
    free(dh);
}

void dh_add_dialogue(DialogueHistory* dh, Oracion* premisa, Oracion* hipotesis, Patron* patron, float creatividad) {
    Dialogue* d = (Dialogue*)malloc(sizeof(Dialogue));
    d->premisa = premisa;
    d->hipotesis = hipotesis;
    d->patron = patron;
    d->creatividad = creatividad;
    d->next = dh->history;
    dh->history = d;
    dh->count++;
    float sum = 0.0f;
    Dialogue* aux = dh->history;
    while (aux) {
        sum += aux->creatividad;
        aux = aux->next;
    }
    dh->threshold_creativity = sum / dh->count;
}

void dh_save_all(DialogueHistory* dh) {
    Dialogue* d = dh->history;
    while (d) {
        int premisa_id = d->premisa ? d->premisa->id : -1;
        int hipotesis_id = d->hipotesis ? d->hipotesis->id : -1;
        if (premisa_id != -1) {
            db_dialogue_save(premisa_id, hipotesis_id, d->patron->tipo, d->creatividad);
        }
        d = d->next;
    }
}

DialogueHistory* dh_load_from_db(void) {
    return db_dialogue_load_history();
}

Oracion* generate_hypothesis(Oracion* premisa, Patron* patron, const char* keyword) {
    if (!premisa) return NULL;

    Patron* patron_usar = patron;
    int liberar_patron = 0;
    if (!patron_usar) {
        TipoPalabra seq[MAX_PATRON_LEN];
        int len = premisa->num_bloques < MAX_PATRON_LEN ? premisa->num_bloques : MAX_PATRON_LEN;
        for (int i = 0; i < len; i++) seq[i] = premisa->b[i].typo_b;
        float sim;
        patron_usar = db_pattern_find_match_copy(seq, len, &sim);
        if (patron_usar && sim > 0.6f) {
            printf("[Usando patrón de BD con similitud %.2f]\n", sim);
            liberar_patron = 1;
        } else {
            patron_usar = patron_from_oracion(premisa->b, premisa->num_bloques);
            liberar_patron = 1;
        }
    }

    Oracion* hip = (Oracion*)malloc(sizeof(Oracion));
    memcpy(hip, premisa, sizeof(Oracion));
    hip->num_bloques = premisa->num_bloques;
    for (int i = 0; i < premisa->num_bloques; i++) {
        strcpy(hip->b[i].block, premisa->b[i].block);
        hip->b[i].typo_b = premisa->b[i].typo_b;
    }

    switch (patron_usar->tipo) {
        case PREGUNTA_SIMP:
            if (hip->num_bloques < MAX_BLOQUES) {
                strcpy(hip->b[hip->num_bloques].block, "?");
                hip->b[hip->num_bloques].typo_b = INDEFINIDO;
                hip->num_bloques++;
            }
            break;
        case PREGUNTA_COMP:
            for (int i = hip->num_bloques; i > 0; i--)
                hip->b[i] = hip->b[i-1];
            strcpy(hip->b[0].block, "qué");
            hip->b[0].typo_b = PREG;
            hip->num_bloques++;
            break;
        case NEGACION_SIMP:
            for (int i = 0; i < hip->num_bloques; i++) {
                if (hip->b[i].typo_b == VERB) {
                    if (hip->num_bloques < MAX_BLOQUES) {
                        for (int j = hip->num_bloques; j > i+1; j--)
                            hip->b[j] = hip->b[j-1];
                        strcpy(hip->b[i+1].block, "no");
                        hip->b[i+1].typo_b = ADV;
                        hip->num_bloques++;
                    }
                    break;
                }
            }
            break;
        case NEGACION_COMP:
            for (int i = hip->num_bloques; i > 0; i--)
                hip->b[i] = hip->b[i-1];
            strcpy(hip->b[0].block, "nunca");
            hip->b[0].typo_b = ADV;
            hip->num_bloques++;
            break;
        default:
            for (int i = 0; i < hip->num_bloques; i++) {
                if (hip->b[i].typo_b == SUST || hip->b[i].typo_b == VERB) {
                    strncpy(hip->b[i].block, keyword, WORD_LENGTH-1);
                    hip->b[i].block[WORD_LENGTH-1] = '\0';
                    break;
                }
            }
            break;
    }

    hip->clave.typo_b = INDEFINIDO;
    for (int i = 0; i < hip->num_bloques; i++) {
        if (hip->b[i].typo_b == SUST) {
            strcpy(hip->clave.block, hip->b[i].block);
            hip->clave.typo_b = SUST;
            break;
        }
    }
    if (hip->clave.typo_b == INDEFINIDO) {
        for (int i = 0; i < hip->num_bloques; i++) {
            if (hip->b[i].typo_b == VERB) {
                strcpy(hip->clave.block, hip->b[i].block);
                hip->clave.typo_b = VERB;
                break;
            }
        }
    }
    hip->frecuencia = premisa->frecuencia;
    hip->tim = premisa->tim;

    db_pattern_save(patron_usar);
    if (liberar_patron) patron_free(patron_usar);
    return hip;
}

float compute_creativity(Oracion* premisa, Oracion* hipotesis, Patron* patron) {
    if (!premisa || !hipotesis) return 0.3f;
    for (int i = 0; i < premisa->num_bloques; i++) {
        if (premisa->b[i].typo_b == SUST) {
            for (int j = 0; j < hipotesis->num_bloques; j++) {
                if (hipotesis->b[j].typo_b == SUST &&
                    strcmp(premisa->b[i].block, hipotesis->b[j].block) == 0) {
                    return 0.9f;
                }
            }
        }
    }
    for (int i = 0; i < premisa->num_bloques; i++) {
        if (premisa->b[i].typo_b == VERB) {
            for (int j = 0; j < hipotesis->num_bloques; j++) {
                if (hipotesis->b[j].typo_b == VERB &&
                    strcmp(premisa->b[i].block, hipotesis->b[j].block) == 0) {
                    return 0.7f;
                }
            }
        }
    }
    return 0.5f;
}
