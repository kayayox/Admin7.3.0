#ifndef TOKENIZER_H
#define TOKENIZER_H

#include "../../config.h"
#include <stddef.h>

typedef enum {
    TOKEN_WORD,
    TOKEN_NUMBER,
    TOKEN_DATE
} TokenType;

typedef struct {
    char tokens[MAX_TOKEN][WORD_LENGTH];
    int types[MAX_TOKEN];
    int num_tokens;
    int total_chars;
    int total_letters;
    int lengths[MAX_TOKEN];
} TokenList;

void init_tokenlist(TokenList* tokens);
TokenList* tokenize(const char* input);
void free_token_list(TokenList* tl);

#endif
