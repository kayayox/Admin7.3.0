#include "vocab.h"
#include <stdlib.h>
#include <string.h>

Vocabulary* vocab_create(void) {
    Vocabulary* v = (Vocabulary*)malloc(sizeof(Vocabulary));
    v->vocab_size = 0;
    v->idx2word = NULL;
    return v;
}

void vocab_free(Vocabulary* v) {
    if (!v) return;
    if (v->idx2word) {
        for (int i = 0; i < v->vocab_size; i++) free(v->idx2word[i]);
        free(v->idx2word);
    }
    free(v);
}

void vocab_build(Vocabulary* v, const char** words, int word_count) {
    // Contar únicas
    int unique = 0;
    char** unique_words = (char**)malloc(word_count * sizeof(char*));
    for (int i = 0; i < word_count; i++) {
        int found = 0;
        for (int j = 0; j < unique; j++) {
            if (strcmp(words[i], unique_words[j]) == 0) { found = 1; break; }
        }
        if (!found) {
            unique_words[unique] = strdup(words[i]);
            unique++;
        }
    }
    v->vocab_size = unique;
    v->idx2word = (char**)malloc(unique * sizeof(char*));
    for (int i = 0; i < unique; i++) {
        v->idx2word[i] = unique_words[i];
    }
    free(unique_words);
}

int vocab_lookup(const Vocabulary* v, const char* word) {
    for (int i = 0; i < v->vocab_size; i++)
        if (strcmp(v->idx2word[i], word) == 0) return i;
    return -1;
}

void vocab_save(const Vocabulary* v, const char* filename) {
    FILE* f = fopen(filename, "wb");
    if (!f) return;
    fwrite(&v->vocab_size, sizeof(int), 1, f);
    for (int i = 0; i < v->vocab_size; i++) {
        int len = strlen(v->idx2word[i]) + 1;
        fwrite(&len, sizeof(int), 1, f);
        fwrite(v->idx2word[i], sizeof(char), len, f);
    }
    fclose(f);
}

Vocabulary* vocab_load(const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (!f) return NULL;
    Vocabulary* v = vocab_create();
    fread(&v->vocab_size, sizeof(int), 1, f);
    v->idx2word = (char**)malloc(v->vocab_size * sizeof(char*));
    for (int i = 0; i < v->vocab_size; i++) {
        int len;
        fread(&len, sizeof(int), 1, f);
        v->idx2word[i] = (char*)malloc(len);
        fread(v->idx2word[i], sizeof(char), len, f);
    }
    fclose(f);
    return v;
}
