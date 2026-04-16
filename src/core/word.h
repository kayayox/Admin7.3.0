#ifndef WORD_H
#define WORD_H

#include "../../config.h"
#include <stdbool.h>

// Enumeraciones
typedef enum {
    SING, PLUR, NONE
} Cantidad;

typedef enum {
    PASS, PRES, FUTR, INDETERMINADO
} Tiempo;

typedef enum {
    COMPARA, SUPERLA, POSIT, INTENS, INTERRG, NEGAT, RELAT, CUANTI, NON
} Grado;

typedef enum {
    PRIM, SEGU, TERC, NIN
} Persona;

typedef enum {
    MASC, FEME, NEUT
} Genero;

typedef enum {
    PRON, ART, ADJT, SUST, VERB, PREG, ADV, SENS, PREP, POSE, RELT, NUM, CONJ, CONT, CUANT, DEMS, DATE, INDEFINIDO
} TipoPalabra;

// Estructura principal de palabra
typedef struct Word {
    char palabra[WORD_LENGTH];
    char significado[256];
    int num_relacionadas;
    int num_variantes;
    char variantes[MAX_VARIANTES][WORD_LENGTH];
    char relacionadas[MAX_VARIANTES][WORD_LENGTH];
    double valor_relacion[MAX_VARIANTES];
    TipoPalabra tipo;
    Cantidad cantidad;
    Tiempo tiempo;
    Genero genero;
    Grado grado;
    Persona persona;
    float confianza;
} Word;

// Funciones básicas
Word* word_create(const char* palabra);
void word_init(Word* w);
void word_free(Word* w);
bool word_compare(Word* a,Word* b,int flag);//flag=1:para compara similitud,2:para comparar con relacionadas,3:para Tipo
                                            //4:para comparar genero,5:para comparar cantidad,0:para similitud de significado
void word_show_detail(const Word* w);
bool word_search(Word* w);
void word_save(Word* w);

#endif // WORD_H
