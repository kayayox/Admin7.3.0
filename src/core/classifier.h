#ifndef CLASSIFIER_H
#define CLASSIFIER_H

#include "word.h"

// Umbral para considerar confianza media/baja
#define CONFIANZA_MEDIA 0.5f

// Contexto ampliado para clasificación
typedef struct {
    const char* texto_previo;       // oración completa anterior (opcional)
    const char* palabra_anterior;   // token anterior en texto plano
    const char* palabra_siguiente;  // token siguiente (opcional)
    int es_primera_de_oracion;      // 1 si va después de punto o inicio de texto
    int tiene_mayuscula_inicial;    // para detectar nombres propios
    char puntuacion_anterior;       // '.', ',', ';', etc. (0 si no hay)
    TipoPalabra categoria_anterior; // tipo gramatical de la palabra previa (si se conoce)
} ContextInfo;

void inic_context(const char* line,ContextInfo* ctx);

// Clasificación autónoma
void sentence_classify_auto(Word** words, int num_words, const ContextInfo* ctx);

// Función legacy (para una sola palabra)
void word_classify_auto(Word* w, const ContextInfo* ctx);

// Generar significado por defecto
void word_generate_default_meaning(Word* w, const char* contexto);

#endif // CLASSIFIER_H
