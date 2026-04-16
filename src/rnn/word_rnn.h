#ifndef WORD_RNN_H
#define WORD_RNN_H

#include "../../config.h"
#include "vocab.h"

typedef struct {
    float** Wxh;
    float** Whh;
    float** Why;
    float*  bh;
    float*  by;
    float** dWxh;
    float** dWhh;
    float** dWhy;
    float*  dbh;
    float*  dby;
    float** h_states;
    float** x_states;
    int*    y_targets;
    int vocab_size;
    int hidden_size;
} WordRNN;

WordRNN* word_rnn_create(int vocab_size, int hidden_size);
void word_rnn_free(WordRNN* m);

void word_rnn_train(WordRNN* m, int* data, int data_len, int epochs,
                    int seq_length, float lr, int verbose);
void word_rnn_generate(WordRNN* m, Vocabulary* vocab, int num_words,char array[num_words][WORD_LENGTH], const char* seed_word);

void word_rnn_save_weights(const WordRNN* m, const char* filename);
WordRNN* word_rnn_load_weights(const char* filename);

#endif
