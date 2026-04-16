#ifndef VOCAB_H
#define VOCAB_H

#include <stdio.h>

typedef struct {
    int vocab_size;
    char** idx2word;
} Vocabulary;

Vocabulary* vocab_create(void);
void vocab_free(Vocabulary* v);
void vocab_build(Vocabulary* v, const char** words, int word_count);
int vocab_lookup(const Vocabulary* v, const char* word);
void vocab_save(const Vocabulary* v, const char* filename);
Vocabulary* vocab_load(const char* filename);

#endif
