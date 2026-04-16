#include "tokenizer.h"
#include "utf8_utils.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>

static int es_caracter_palabra_utf8(const char* str, size_t* consumed) {
    unsigned char c = (unsigned char)*str;
    if (c < 0x80) {
        *consumed = 1;
        return isalnum(c) || c == '\'' || c == '-' || c == '.' || c == ',' || c == '/';
    }
    int len = 0;
    if ((c & 0xE0) == 0xC0) len = 2;
    else if ((c & 0xF0) == 0xE0) len = 3;
    else if ((c & 0xF8) == 0xF0) len = 4;
    else return 0;
    *consumed = len;
    size_t dummy;
    return utf8_isalpha(str, &dummy);
}

static bool es_fecha(const char* token) {
    int y, m, d;
    // YYYY-MM-DD
    if (sscanf(token, "%d-%d-%d", &y, &m, &d) == 3) {
        if (y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= 31)
            return true;
    }
    // DD/MM/YYYY
    if (sscanf(token, "%d/%d/%d", &d, &m, &y) == 3) {
        if (y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= 31)
            return true;
    }
    // YYYY/MM/DD
    if (sscanf(token, "%d/%d/%d", &y, &m, &d) == 3) {
        if (y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= 31)
            return true;
    }
    // DD.MM.YYYY
    if (sscanf(token, "%d.%d.%d", &d, &m, &y) == 3) {
        if (y >= 1 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= 31)
            return true;
    }
    return false;
}

static bool es_numero(const char* token) {
    if (!token || *token == '\0') return false;
    size_t len = strlen(token);
    char buffer[len + 1];
    strcpy(buffer, token);
    for (char* p = buffer; *p; p++) {
        if (*p == ',') *p = '.';
    }
    char* end;
    strtod(buffer, &end);

    size_t numero=0;
    for(size_t i=0;i<len;i++){
        if(!isalpha(buffer[i]) || buffer[i] == '.' || buffer[i] == ',')numero+=1;
    }

    return (*end == '\0' || numero==len);
}

static TokenType classify_token(const char* token) {
    if (es_fecha(token)) return TOKEN_DATE;
    if (es_numero(token)) return TOKEN_NUMBER;
    return TOKEN_WORD;
}

void init_tokenlist(TokenList* tokens){
    if(!tokens) return;
    for(int i = 0; i < MAX_TOKEN; i++){
        for(int j = 0; j < WORD_LENGTH; j++)
            tokens->tokens[i][j] = '\0';
        tokens->lengths[i] = 0;
        tokens->types[i] = TOKEN_WORD;
    }
    tokens->num_tokens = 0;
    tokens->total_chars = 0;
    tokens->total_letters = 0;
}

TokenList* tokenize(const char* input) {
    if (!input) return NULL;
    TokenList* tl = (TokenList*)calloc(1, sizeof(TokenList));
    if (!tl) return NULL;

    init_tokenlist(tl);
    int i = 0;
    while (input[i] != '\0' && tl->num_tokens < MAX_TOKEN) {
        size_t consumed;
        while (input[i] != '\0') {
            if (es_caracter_palabra_utf8(input + i, &consumed))
                break;
            i += (consumed > 0) ? consumed : 1;
        }
        if (input[i] == '\0') break;

        int inicio = i;
        while (input[i] != '\0') {
            size_t c;
            if (!es_caracter_palabra_utf8(input + i, &c))
                break;
            i += c;
        }
        int longitud = i - inicio;
        if (longitud > WORD_LENGTH - 1)
            longitud = WORD_LENGTH - 1;
        strncpy(tl->tokens[tl->num_tokens], input + inicio, longitud);
        tl->tokens[tl->num_tokens][longitud] = '\0';
        tl->lengths[tl->num_tokens] = longitud;
        tl->total_letters += longitud;
        tl->types[tl->num_tokens] = classify_token(tl->tokens[tl->num_tokens]);
        tl->num_tokens++;
    }
    return tl;
}

void free_token_list(TokenList* tl) {
    free(tl);
}
