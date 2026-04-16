#ifndef CONFIG_H
#define CONFIG_H

// ------------------------------------------------------------
// Constantes generales
// ------------------------------------------------------------
#define WORD_LENGTH         48
#define MAX_BLOQUES         15
#define MAX_VARIANTES       16
#define MAX_PATRON_LEN      16
#define MAX_TOKEN           512
#define MAX_DATA            1024

// Rutas
#define DB_PATH             "data/aprendizaje.db"

// ------------------------------------------------------------
// Parámetros del RNN
// ------------------------------------------------------------
#define DEFAULT_HIDDEN_SIZE     64
#define DEFAULT_SEQ_LENGTH      10
#define DEFAULT_LEARNING_RATE   0.01f
#define DEFAULT_EPOCHS          512

// ------------------------------------------------------------
// Umbrales de confianza
// ------------------------------------------------------------
#define CONFIANZA_ALTA      0.8f
#define CONFIANZA_MEDIA     0.5f
#define CONFIANZA_BAJA      0.3f

#define WORD_FREQ_PATH "data/word_freq.txt"

#endif // CONFIG_H
