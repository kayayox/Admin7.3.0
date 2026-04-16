// generate_freq_list.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_WORD 128
#define MAX_ENTRIES 50000
#define TOP_N 2000

typedef struct {
    char word[MAX_WORD];
    int freq;
} WordFreq;

int compare_freq(const void* a, const void* b) {
    return ((WordFreq*)b)->freq - ((WordFreq*)a)->freq;
}

// Normalizar palabra a minúsculas y eliminar acentos básicos
void normalize(char* out, const char* in) {
    int i = 0, j = 0;
    while (in[i] && j < MAX_WORD-1) {
        char c = tolower(in[i]);
        // Conversión simple de acentos (puedes ampliarla)
        if (c == 'á') c = 'a';
        else if (c == 'é') c = 'e';
        else if (c == 'í') c = 'i';
        else if (c == 'ó') c = 'o';
        else if (c == 'ú') c = 'u';
        else if (c == 'ü') c = 'u';
        if (c >= 'a' && c <= 'z') out[j++] = c;
        i++;
    }
    out[j] = '\0';
}

int main() {
    FILE* fin = fopen("Subtlex-ESP.txt", "r");
    if (!fin) {
        fprintf(stderr, "Error: No se encuentra Subtlex-ESP.txt\n");
        return 1;
    }

    WordFreq entries[MAX_ENTRIES];
    int num = 0;

    char line[512];
    // Saltar cabecera
    fgets(line, sizeof(line), fin);

    while (fgets(line, sizeof(line), fin) && num < MAX_ENTRIES) {
        char palabra_orig[MAX_WORD];
        int frecuencia;
        // Formato esperado: Palabra\tFrecuencia\t... (varias columnas)
        if (sscanf(line, "%s %d", palabra_orig, &frecuencia) == 2) {
            char norm[MAX_WORD];
            normalize(norm, palabra_orig);
            if (strlen(norm) < 2) continue; // descartar letras sueltas
            // buscar si ya existe
            int found = 0;
            for (int i = 0; i < num; i++) {
                if (strcmp(entries[i].word, norm) == 0) {
                    entries[i].freq += frecuencia;
                    found = 1;
                    break;
                }
            }
            if (!found) {
                strcpy(entries[num].word, norm);
                entries[num].freq = frecuencia;
                num++;
            }
        }
    }
    fclose(fin);

    // Ordenar por frecuencia descendente
    qsort(entries, num, sizeof(WordFreq), compare_freq);

    // Guardar las TOP_N
    FILE* fout = fopen("word_freq.txt", "w");
    if (!fout) {
        perror("Error al crear word_freq.txt");
        return 1;
    }
    int limit = (num < TOP_N) ? num : TOP_N;
    for (int i = 0; i < limit; i++) {
        fprintf(fout, "%s %d\n", entries[i].word, entries[i].freq);
    }
    fclose(fout);

    printf("Generado word_freq.txt con %d palabras (top %d).\n", limit, TOP_N);
    return 0;
}
