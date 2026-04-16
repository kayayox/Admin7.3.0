#include "reasoning.h"
#include "../core/word.h"
#include "../core/classifier.h"
#include "../core/feedback.h"
#include "../core/morphology.h"
#include "../db/db_manager.h"
#include "../db/db_sentence.h"
#include "../db/db_dialogue.h"
#include "../db/db_pattern.h"
#include "../nlp/tokenizer.h"
#include "../rnn/word_rnn.h"
#include "../dialogue/dialogue.h"
#include "../nlp/lista_variant.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

static DialogueHistory* dh = NULL;
static WordRNN* rnn_model = NULL;
static Vocabulary* rnn_vocab = NULL;

// ------------------------------------------------------------
// Declaraciones de funciones auxiliares (definidas después)
// ------------------------------------------------------------
static void show_help(void);
static void process_learning(const char* line);
static void generate_response(void);
static void show_stats(void);
static void analyze_relations(void);
static void train_rnn(void);
static void generate_rnn(void);
static void show_dialogues(void);
static void generate_hypothesis_from_last(const char* keyword);
static void db_maintenance(void);
static int contains_command(const char* line, const char* const* keywords, int num_keywords);

// ------------------------------------------------------------
// Tabla de palabras clave para comandos (asociadas a acciones)
// ------------------------------------------------------------
typedef struct {
    const char* keywords[4];    // hasta 4 sinónimos
    void (*action)(const char* arg); // acción, puede recibir argumento (resto de línea)
    const char* description;
} Command;

static void cmd_help(const char* arg) { (void)arg; show_help(); }
static void cmd_genera(const char* arg) { (void)arg; generate_response(); }
static void cmd_estado(const char* arg) { (void)arg; show_stats(); }
static void cmd_analiza(const char* arg) { (void)arg; analyze_relations(); }
static void cmd_entrenar(const char* arg) { (void)arg; train_rnn(); }
static void cmd_gen_rnn(const char* arg) { (void)arg; generate_rnn(); }
static void cmd_dialogos(const char* arg) { (void)arg; show_dialogues(); }
static void cmd_hipotesis(const char* arg) { generate_hypothesis_from_last(arg); }
static void cmd_limpiar(const char* arg) { (void)arg; db_maintenance(); }
static void cmd_salir(const char* arg) { (void)arg; /* se maneja aparte */ }

static Command commands[] = {
    { {"ayuda", "help", "?", ""}, cmd_help, "Muestra esta ayuda" },
    { {"genera", "responde", "dime", ""}, cmd_genera, "Genera una respuesta autónoma" },
    { {"estado", "stats", "estadísticas", ""}, cmd_estado, "Muestra estadísticas actuales" },
    { {"analiza", "relaciones", "analizar", ""}, cmd_analiza, "Analiza relaciones de la última frase" },
    { {"entrenar rnn", "rnn entrenar", "entrena", ""}, cmd_entrenar, "Entrena el modelo RNN" },
    { {"generar rnn", "rnn generar", "gen rnn", ""}, cmd_gen_rnn, "Genera texto con RNN" },
    { {"dialogos", "historial", "conversaciones", ""}, cmd_dialogos, "Muestra historial de diálogos" },
    { {"hipotesis", "hipótesis", "supón", ""}, cmd_hipotesis, "Genera hipótesis desde último diálogo (ej: hipotesis lluvia)" },
    { {"limpiar", "depurar", "mantenimiento", ""}, cmd_limpiar, "Ejecuta mantenimiento de la base de datos" },
    { {"salir", "exit", "quit", "adiós"}, cmd_salir, "Guarda y sale" }
};
static const int num_commands = sizeof(commands) / sizeof(commands[0]);

// ------------------------------------------------------------
// Inicialización y cierre del subsistema
// ------------------------------------------------------------
void reasoning_init(void) {
    dh = dh_load_from_db();
    if (!dh) dh = dh_create();
    // Intentar cargar modelo RNN si existe
    rnn_model = word_rnn_load_weights("modelo_rnn.bin");
    if (rnn_model) {
        rnn_vocab = vocab_load("modelo_rnn.vocab");
        if (!rnn_vocab) {
            word_rnn_free(rnn_model);
            rnn_model = NULL;
        }
    }
}

void reasoning_shutdown(void) {
    if (dh) {
        dh_save_all(dh);
        dh_free(dh);
        dh = NULL;
    }
    if (rnn_model) {
        word_rnn_free(rnn_model);
        rnn_model = NULL;
    }
    if (rnn_vocab) {
        vocab_free(rnn_vocab);
        rnn_vocab = NULL;
    }
}

// ------------------------------------------------------------
// Función principal: bucle REPL con detección de comandos
// ------------------------------------------------------------
void repl_loop(void) {
    char* line = NULL;
    size_t n = 0;
    printf("\n🧠 Sistema Autónomo de Aprendizaje\n");
    printf("Escribe una frase para que aprenda, o un comando natural.\n");
    show_help();

    while (1) {
        printf("\n> ");
        if (getline(&line, &n, stdin) == -1) break;
        // Eliminar salto de línea
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;

        // Normalizar: convertir a minúsculas para facilitar detección de comandos
        char* lower_line = strdup(line);
        for (char* p = lower_line; *p; p++) *p = tolower(*p);

        int command_found = 0;
        for (int i = 0; i < num_commands; i++) {
            for (int k = 0; k < 4 && commands[i].keywords[k][0] != '\0'; k++) {
                if (strstr(lower_line, commands[i].keywords[k]) != NULL) {
                    // Si es el comando "salir", terminamos
                    if (i == num_commands - 1) { // último es salir
                        free(lower_line);
                        free(line);
                        printf("👋 Guardando...\n");
                        return;
                    }
                    // Extraer argumento si existe (para hipotesis)
                    const char* arg = "";
                    if (commands[i].action == cmd_hipotesis) {
                        // Buscar después de la palabra clave
                        char* pos = strstr(lower_line, commands[i].keywords[k]);
                        if (pos) {
                            arg = pos + strlen(commands[i].keywords[k]);
                            while (isspace(*arg)) arg++;
                        }
                    }
                    commands[i].action(arg);
                    command_found = 1;
                    break;
                }
            }
            if (command_found) break;
        }

        if (!command_found) {
            // No se detectó comando -> aprendizaje
            process_learning(line);
        }
        free(lower_line);
    }
    free(line);
}

// ------------------------------------------------------------
// Funciones auxiliares (implementaciones mejoradas)
// ------------------------------------------------------------
static void show_help(void) {
    printf("\n📚 Comandos disponibles (pueden ir dentro de una frase):\n");
    for (int i = 0; i < num_commands - 1; i++) { // omitir "salir"
        printf("  • ");
        for (int k = 0; k < 4 && commands[i].keywords[k][0] != '\0'; k++) {
            printf("%s", commands[i].keywords[k]);
            if (commands[i].keywords[k+1][0] != '\0') printf(", ");
        }
        printf(" → %s\n", commands[i].description);
    }
    printf("  • salir, exit, quit → Guarda y sale\n");
}

static void process_learning(const char* line) {
    TokenList* tokens = tokenize(line);
    if (!tokens || tokens->num_tokens == 0) {
        printf("📝 Frase vacía. No aprendo nada.\n");
        free_token_list(tokens);
        return;
    }

    // Guardar variantes (para contexto futuro)
    Lista_Var* lv = (Lista_Var*)malloc(sizeof(Lista_Var));
    inic_Lista_Doble(lv);
    for (int i = 0; i < tokens->num_tokens; i++) {
        Variant v;
        recognize(&v, tokens->tokens[i]);
        insertar_append_Doble(lv, v);
    }
    guardar_Datos_variant(lv);
    // Liberar lista (pendiente: implementar free_lista_variant, por ahora no hay fuga grave)
    free(lv);

    // Crear objetos Word y clasificar
    Word* words = (Word*)calloc(tokens->num_tokens, sizeof(Word));
    for (int i = 0; i < tokens->num_tokens; i++) {
        strcpy(words[i].palabra, tokens->tokens[i]);
        if (tokens->types[i] == TOKEN_WORD) {
            word_classify_auto(&words[i], NULL);
        } else if (tokens->types[i] == TOKEN_NUMBER) {
            words[i].tipo = NUM;
            words[i].confianza = 0.99f;
        } else if (tokens->types[i] == TOKEN_DATE) {
            words[i].tipo = DATE;
            words[i].confianza = 0.99f;
        }
        word_save(&words[i]);
    }

    // Crear oración y guardar
    Oracion* oracion = db_oracion_from_words(words, tokens->num_tokens);
    if (oracion) {
        int oid = db_oracion_save(oracion);
        oracion->id = oid;
        Patron* patron = patron_from_oracion(oracion->b, oracion->num_bloques);
        db_pattern_save(patron);
        const char* keyword = oracion->clave.block;
        Oracion* hipotesis = generate_hypothesis(oracion, patron, keyword);
        float creat = compute_creativity(oracion, hipotesis, patron);
        dh_add_dialogue(dh, oracion, hipotesis, patron, creat);
        dh_save_all(dh);
        printf("💡 Aprendido: \"%s\" (creatividad: %.2f)\n", line, creat);
    } else {
        printf("⚠️ No se pudo estructurar la oración.\n");
    }

    free(words);
    free_token_list(tokens);
}

static void generate_response(void) {
    // 1. Si hay historial de diálogos, usar la última premisa para generar una hipótesis
    /*if (dh && dh->history) {
        Dialogue* last = dh->history;
        if (last->premisa) {
            // Generar hipótesis usando la misma palabra clave de la premisa
            Oracion* hip = generate_hypothesis(last->premisa, last->patron, last->premisa->clave.block);
            if (hip) {
                printf("💬 Respuesta generada: ");
                for (int i = 0; i < hip->num_bloques; i++)
                    printf("%s ", hip->b[i].block);
                printf("\n");
                db_oracion_free(hip);
                return;
            }
        }
    }*/

    // 2. Si no hay diálogos o falló la generación, intentar con el modelo RNN
    if (rnn_model && rnn_vocab) {
        printf("🤖 Generando respuesta con RNN...\n");
        // Elegir una palabra aleatoria del vocabulario como semilla
        int idx = rand() % rnn_vocab->vocab_size;
        char seed[WORD_LENGTH];
        strcpy(seed, rnn_vocab->idx2word[idx]);
        int num_palabras = 6;  // longitud de la respuesta generada
        char buffer[num_palabras][WORD_LENGTH];
        word_rnn_generate(rnn_model, rnn_vocab, num_palabras, buffer, seed);
        printf("💬 Respuesta RNN: ");
        for (int i = 0; i < num_palabras; i++)
            printf("%s ", buffer[i]);
        printf("\n");
        return;
    }

    // 3. Si nada está disponible, informar al usuario
    printf("🤔 Aún no tengo suficiente información para responder.\n");
    printf("   Aprende más frases o entrena el RNN (comando 'entrenar rnn').\n");
}

static void show_stats(void) {
    if (!dh) return;
    printf("\n📈 Estadísticas actuales:\n");
    printf("   Diálogos almacenados: %u\n", dh->count);
    printf("   Creatividad media: %.2f\n", dh->threshold_creativity);
    // Mostrar total de palabras en BD
    sqlite3* db = db_get_handle();
    if (db) {
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM palabras", -1, &stmt, NULL);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            printf("   Palabras en BD: %d\n", sqlite3_column_int(stmt, 0));
        }
        sqlite3_finalize(stmt);
    }
}

static void analyze_relations(void) {
    printf("\n🔍 ANÁLISIS DE RELACIONES\n");
    sqlite3* db = db_get_handle();
    if (!db) { printf("BD no disponible.\n"); return; }
    sqlite3_stmt* stmt;
    const char* sql = "SELECT palabra, tipo, confianza FROM palabras ORDER BY id DESC LIMIT 10";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return;
    printf("Últimas palabras aprendidas:\n");
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* p = (const char*)sqlite3_column_text(stmt, 0);
        int t = sqlite3_column_int(stmt, 1);
        float c = (float)sqlite3_column_double(stmt, 2);
        printf("  • %s (%s, confianza %.0f%%)\n", p, tipo_a_texto(t), c*100);
    }
    sqlite3_finalize(stmt);

    const char* sql2 = "SELECT palabra, tipo_correcto, COUNT(*) FROM feedback GROUP BY palabra, tipo_correcto ORDER BY COUNT(*) DESC LIMIT 10";
    sqlite3_prepare_v2(db, sql2, -1, &stmt, NULL);
    printf("\nRelaciones aprendidas por corrección:\n");
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* p = (const char*)sqlite3_column_text(stmt, 0);
        int t = sqlite3_column_int(stmt, 1);
        int cnt = sqlite3_column_int(stmt, 2);
        printf("  • %s → %s (%d veces)\n", p, tipo_a_texto(t), cnt);
    }
    sqlite3_finalize(stmt);
}

static void train_rnn(void) {
    printf("\n🧠 ENTRENAMIENTO RNN\n");
    int corpus_len;
    char** words = db_build_corpus(&corpus_len);
    if (!words || corpus_len == 0) {
        printf("No hay suficientes palabras en la BD.\n");
        if (words) free(words);
        return;
    }
    int seq_len = DEFAULT_SEQ_LENGTH;
    if (corpus_len < seq_len + 1) {
        printf("Corpus pequeño. Reduciendo seq_length a %d.\n", corpus_len - 1);
        seq_len = (corpus_len - 1 > 1) ? corpus_len - 1 : 1;
    }
    Vocabulary* vocab = vocab_create();
    vocab_build(vocab, (const char**)words, corpus_len);
    printf("Vocabulario: %d palabras.\n", vocab->vocab_size);
    if (vocab->vocab_size < 10) {
        printf("Vocabulario demasiado pequeño (mínimo 10 palabras).\n");
        vocab_free(vocab);
        for (int i = 0; i < corpus_len; i++) free(words[i]);
        free(words);
        return;
    }
    int* data = (int*)malloc(corpus_len * sizeof(int));
    for (int i = 0; i < corpus_len; i++) {
        data[i] = vocab_lookup(vocab, words[i]);
    }
    WordRNN* model = word_rnn_load_weights("modelo_rnn.bin");
    if (!model) {
        model = word_rnn_create(vocab->vocab_size, DEFAULT_HIDDEN_SIZE);
    }
    printf("Entrenando %d épocas...\n", DEFAULT_EPOCHS);
    word_rnn_train(model, data, corpus_len, DEFAULT_EPOCHS, seq_len, DEFAULT_LEARNING_RATE, 1);
    word_rnn_save_weights(model, "modelo_rnn.bin");
    vocab_save(vocab, "modelo_rnn.vocab");
    printf("✅ Modelo guardado.\n");
    word_rnn_free(model);
    vocab_free(vocab);
    free(data);
    for (int i = 0; i < corpus_len; i++) free(words[i]);
    free(words);
}

static void generate_rnn(void) {
    printf("\n🤖 GENERACIÓN RNN\n");
    if (!rnn_model) {
        rnn_model = word_rnn_load_weights("modelo_rnn.bin");
        if (!rnn_model) { printf("No hay modelo entrenado. Ejecute 'entrenar rnn' primero.\n"); return; }
        rnn_vocab = vocab_load("modelo_rnn.vocab");
        if (!rnn_vocab) {
            printf("Vocabulario no encontrado.\n");
            word_rnn_free(rnn_model);
            rnn_model = NULL;
            return;
        }
    }
    char seed[WORD_LENGTH];
    printf("Palabra semilla (vacío para aleatoria): ");
    fflush(stdout);
    if (!fgets(seed, WORD_LENGTH, stdin)) return;
    seed[strcspn(seed, "\n")] = '\0';
    if (strlen(seed) == 0) {
        int idx = rand() % rnn_vocab->vocab_size;
        strcpy(seed, rnn_vocab->idx2word[idx]);
        printf("Semilla aleatoria: '%s'\n", seed);
    }
    printf("Número de palabras a generar: ");
    char numbuf[16];
    if (!fgets(numbuf, sizeof(numbuf), stdin)) return;
    int num = atoi(numbuf);
    if (num <= 0) num = 20;
    char array[num][WORD_LENGTH];
    word_rnn_generate(rnn_model, rnn_vocab, num, array, seed);
    printf("🔮 Generación: ");
    for (int i = 0; i < num; i++) printf("%s ", array[i]);
    printf("\n");
}

static void show_dialogues(void) {
    if (!dh || !dh->history) {
        printf("No hay diálogos registrados.\n");
        return;
    }
    Dialogue* d = dh->history;
    int idx = 1;
    printf("\n📜 HISTORIAL DE DIÁLOGOS\n");
    while (d) {
        printf("%d. Premisa: ", idx++);
        if (d->premisa) {
            for (int i = 0; i < d->premisa->num_bloques; i++)
                printf("%s ", d->premisa->b[i].block);
        }
        printf("\n   Hipótesis: ");
        if (d->hipotesis) {
            for (int i = 0; i < d->hipotesis->num_bloques; i++)
                printf("%s ", d->hipotesis->b[i].block);
        } else {
            printf("(ninguna)");
        }
        printf("\n   Creatividad: %.2f\n", d->creatividad);
        d = d->next;
    }
}

static void generate_hypothesis_from_last(const char* keyword) {
    if (!dh || !dh->history) {
        printf("No hay premisa previa.\n");
        return;
    }
    Dialogue* last = dh->history;
    if (!last->premisa) {
        printf("Premisa inválida.\n");
        return;
    }
    char kw[WORD_LENGTH];
    if (keyword && strlen(keyword) > 0) {
        strncpy(kw, keyword, WORD_LENGTH-1);
        kw[WORD_LENGTH-1] = '\0';
    } else {
        strcpy(kw, last->premisa->clave.block);
    }
    Oracion* hip = generate_hypothesis(last->premisa, last->patron, kw);
    if (hip) {
        printf("💭 Hipótesis generada: ");
        for (int i = 0; i < hip->num_bloques; i++)
            printf("%s ", hip->b[i].block);
        printf("\n");
        db_oracion_free(hip);
    }
}

// ------------------------------------------------------------
// Mantenimiento de base de datos
// ------------------------------------------------------------
static void db_maintenance(void) {
    printf("🧹 Ejecutando mantenimiento de base de datos...\n");
    sqlite3* db = db_get_handle();
    if (!db) { printf("Error: BD no disponible.\n"); return; }

    // 1. Eliminar duplicados en palabras (mantener el de menor id)
    int changes;
    sqlite3_exec(db, "DELETE FROM palabras WHERE id NOT IN (SELECT MIN(id) FROM palabras GROUP BY palabra)", NULL, NULL, NULL);
    changes = sqlite3_total_changes(db);
    printf("   - Duplicados eliminados: %d registros.\n", changes);

    // 2. Palabras huérfanas (sin relación ni bloque)
    sqlite3_exec(db, "DELETE FROM palabras WHERE id NOT IN (SELECT DISTINCT palabra_id FROM relaciones UNION SELECT DISTINCT w.id FROM palabras w JOIN bloques b ON b.bloque_texto = w.palabra)", NULL, NULL, NULL);
    changes = sqlite3_total_changes(db);
    printf("   - Palabras huérfanas eliminadas: %d.\n", changes);

    // 3. Diálogos antiguos (>90 días)
    sqlite3_exec(db, "DELETE FROM dialogos WHERE timestamp < datetime('now', '-90 days')", NULL, NULL, NULL);
    changes = sqlite3_total_changes(db);
    printf("   - Diálogos antiguos eliminados: %d.\n", changes);

    // 4. Feedback antiguo (>180 días)
    sqlite3_exec(db, "DELETE FROM feedback WHERE timestamp < datetime('now', '-180 days')", NULL, NULL, NULL);
    changes = sqlite3_total_changes(db);
    printf("   - Feedback antiguo eliminado: %d.\n", changes);

    // 5. Vacuum (optimizar espacio)
    sqlite3_exec(db, "VACUUM", NULL, NULL, NULL);
    printf("   - Base de datos optimizada (VACUUM).\n");

    // 6. Reforzar confianza de palabras con baja confianza (usando RNN si está disponible)
    if (rnn_model && rnn_vocab) {
        printf("   - Reforzando confianza con RNN...\n");
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, "SELECT id, palabra, tipo, confianza FROM palabras WHERE confianza < 0.4", -1, &stmt, NULL);
        int reinforced = 0;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* word = (const char*)sqlite3_column_text(stmt, 1);
            TipoPalabra old_tag = sqlite3_column_int(stmt, 2);
            // Simular predicción con embedding (podría usarse emb_infer_tag si se implementa)
            // Por ahora solo mostramos que se podría hacer
            reinforced++;
        }
        sqlite3_finalize(stmt);
        printf("   - Palabras candidatas para refuerzo: %d.\n", reinforced);
    } else {
        printf("   - Modelo RNN no disponible, omisión de refuerzo.\n");
    }

    printf("✅ Mantenimiento completado.\n");
}

// Función pública que llama a la interna
void run_db_maintenance(void) {
    db_maintenance();
}
/*#include "reasoning.h"
#include "../core/word.h"
#include "../core/classifier.h"
#include "../core/feedback.h"
#include "../core/morphology.h"
#include "../db/db_manager.h"
#include "../db/db_sentence.h"
#include "../db/db_dialogue.h"
#include "../db/db_pattern.h"
#include "../nlp/tokenizer.h"
#include "../rnn/word_rnn.h"
#include "../dialogue/dialogue.h"
#include "../nlp/lista_variant.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DialogueHistory* dh = NULL;

static void show_help(void) {
    printf("\nComandos:\n");
    printf("  <frase>           - Aprende una nueva frase\n");
    printf("  genera            - Genera una respuesta autónoma\n");
    printf("  estado            - Muestra estadísticas actuales\n");
    printf("  analiza           - Analiza relaciones de la última frase\n");
    printf("  rnn entrenar      - Entrena el modelo RNN\n");
    printf("  rnn generar       - Genera texto con RNN\n");
    printf("  dialogos          - Muestra historial de diálogos\n");
    printf("  hipotesis <palabra> - Genera hipótesis desde último diálogo\n");
    printf("  salir             - Guarda y sale\n");
    printf("  ayuda             - Muestra esta ayuda\n");
}

static void process_learning(const char* line) {
    TokenList* tokens = tokenize(line);
    if (!tokens || tokens->num_tokens == 0) {
        printf("Frase vacía.\n");
        free_token_list(tokens);
        return;
    }

    Lista_Var* lv=malloc(sizeof(Lista_Var));
    inic_Lista_Doble(lv);
    for(int i=0;i<tokens->num_tokens;i++){
        Variant v;
        recognize(&v,tokens->tokens[i]);
        insertar_append_Doble(lv,v);
    }
    guardar_Datos_variant(lv);
    Word* words = (Word*)calloc(tokens->num_tokens, sizeof(Word));
    for (int i = 0; i < tokens->num_tokens; i++) {
        strcpy(words[i].palabra, tokens->tokens[i]);
        if(tokens->types[i]==0){
            word_classify_auto(&words[i], NULL);
        }else if(tokens->types[i]==1){
            words[i].tipo=NUM;
            words[i].confianza=0.99f;
        }else if(tokens->types[i]==2){
            words[i].tipo=DATE;
            words[i].confianza=0.99f;
        }
        word_save(&words[i]);
    }

    Oracion* oracion = db_oracion_from_words(words, tokens->num_tokens);
    if (oracion) {
        int oid = db_oracion_save(oracion);
        oracion->id = oid;
        Patron* patron = patron_from_oracion(oracion->b, oracion->num_bloques);
        db_pattern_save(patron);
        const char* keyword = oracion->clave.block;
        Oracion* hipotesis = generate_hypothesis(oracion, patron, keyword);
        float creat = compute_creativity(oracion, hipotesis, patron);
        dh_add_dialogue(dh, oracion, hipotesis, patron, creat);
        dh_save_all(dh);
        printf("[Diálogo generado] Creatividad: %.2f\n", creat);
    } else {
        printf("No se pudo crear la oración.\n");
    }

    printf("Frase aprendida: ");
    for (int i = 0; i < tokens->num_tokens; i++)
        printf("%s ", tokens->tokens[i]);
    printf("\n");

    free(lv);
    free(words);
    free_token_list(tokens);
}

static void generate_response(void) {
    if (!dh || !dh->history) {
        printf("No tengo suficiente información para responder.\n");
        return;
    }
    if (dh->threshold_creativity > 0.7f)
        printf("¡Interesante! Puedo generar algo creativo.\n");
    else if (dh->threshold_creativity > 0.4f)
        printf("Entiendo el patrón, pero necesito más ejemplos.\n");
    else
        printf("Aún estoy aprendiendo. Dame más frases.\n");
}

static void show_stats(void) {
    if (!dh) return;
    printf("\nEstadísticas actuales:\n");
    printf("Diálogos almacenados: %u\n", dh->count);
    printf("Creatividad media: %.2f\n", dh->threshold_creativity);
}

static void analyze_relations(void) {
    printf("\n=== ANÁLISIS DE RELACIONES ===\n");
    sqlite3* db = db_get_handle();
    if (!db) { printf("BD no disponible.\n"); return; }
    sqlite3_stmt* stmt;
    const char* sql = "SELECT palabra, tipo, confianza FROM palabras ORDER BY id DESC LIMIT 10";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return;
    printf("Últimas palabras aprendidas:\n");
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* p = (const char*)sqlite3_column_text(stmt, 0);
        int t = sqlite3_column_int(stmt, 1);
        float c = (float)sqlite3_column_double(stmt, 2);
        printf("  %s (%s, confianza %.0f%%)\n", p, tipo_a_texto(t), c*100);
    }
    sqlite3_finalize(stmt);

    const char* sql2 = "SELECT palabra, tipo_correcto, COUNT(*) FROM feedback GROUP BY palabra, tipo_correcto ORDER BY COUNT(*) DESC LIMIT 10";
    sqlite3_prepare_v2(db, sql2, -1, &stmt, NULL);
    printf("\nRelaciones aprendidas por corrección:\n");
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* p = (const char*)sqlite3_column_text(stmt, 0);
        int t = sqlite3_column_int(stmt, 1);
        int cnt = sqlite3_column_int(stmt, 2);
        printf("  %s -> %s (%d veces)\n", p, tipo_a_texto(t), cnt);
    }
    sqlite3_finalize(stmt);
}

static void train_rnn(void) {
    printf("\n=== ENTRENAMIENTO RNN ===\n");
    int corpus_len;
    char** words = db_build_corpus(&corpus_len);
    if (!words || corpus_len == 0) {
        printf("No hay suficientes palabras en la BD.\n");
        if (words) free(words);
        return;
    }
    // Usar una variable local para la longitud de secuencia, no modificar la macro
    int seq_len = DEFAULT_SEQ_LENGTH;
    if (corpus_len < seq_len + 1) {
        printf("Corpus demasiado pequeño para seq_length=%d. Reduciendo a %d.\n", seq_len, corpus_len-1);
        if (corpus_len <= 2) { printf("No es posible entrenar.\n"); return; }
        seq_len = corpus_len - 1;
    }
    Vocabulary* vocab = vocab_create();
    vocab_build(vocab, (const char**)words, corpus_len);
    printf("Vocabulario: %d palabras.\n", vocab->vocab_size);
    if (vocab->vocab_size < 10) {
        printf("Vocabulario demasiado pequeño.\n");
        vocab_free(vocab);
        for (int i = 0; i < corpus_len; i++) free(words[i]);
        free(words);
        return;
    }
    int* data = (int*)malloc(corpus_len * sizeof(int));
    for (int i = 0; i < corpus_len; i++) {
        data[i] = vocab_lookup(vocab, words[i]);
    }
    WordRNN* model =word_rnn_load_weights("modelo_rnn.bin");
    if(!model){
        model=word_rnn_create(vocab->vocab_size, DEFAULT_HIDDEN_SIZE);
    }

    printf("Entrenando %d épocas...\n", DEFAULT_EPOCHS);
    word_rnn_train(model, data, corpus_len, DEFAULT_EPOCHS, seq_len, DEFAULT_LEARNING_RATE, 1);
    word_rnn_save_weights(model, "modelo_rnn.bin");
    vocab_save(vocab, "modelo_rnn.vocab");
    printf("Modelo guardado.\n");
    word_rnn_free(model);
    vocab_free(vocab);
    free(data);
    for (int i = 0; i < corpus_len; i++) free(words[i]);
    free(words);
}

static void generate_rnn(void) {
    printf("\n=== GENERACIÓN RNN ===\n");
    WordRNN* model = word_rnn_load_weights("modelo_rnn.bin");
    if (!model) { printf("No hay modelo. Ejecute 'rnn entrenar' primero.\n"); return; }
    Vocabulary* vocab = vocab_load("modelo_rnn.vocab");
    if (!vocab) { printf("Vocabulario no encontrado.\n"); word_rnn_free(model); return; }
    char seed[WORD_LENGTH];
    printf("Palabra semilla: ");
    fflush(stdout);
    if (!fgets(seed, WORD_LENGTH, stdin)) { word_rnn_free(model); vocab_free(vocab); return; }
    seed[strcspn(seed, "\n")] = '\0';
    if (strlen(seed) == 0) {
        int idx = rand() % vocab->vocab_size;
        strcpy(seed, vocab->idx2word[idx]);
        printf("Semilla aleatoria: '%s'\n", seed);
    }
    printf("Número de palabras: ");
    char numbuf[16];
    if (!fgets(numbuf, sizeof(numbuf), stdin)) { word_rnn_free(model); vocab_free(vocab); return; }
    int num = atoi(numbuf);
    if (num <= 0) num = 50;
    char array[num][WORD_LENGTH];
    word_rnn_generate(model, vocab, num,array, seed);
    for(int i=0;i<num;i++)printf("%s ",array[i]);
    word_rnn_free(model);
    vocab_free(vocab);
}

static void show_dialogues(void) {
    if (!dh || !dh->history) {
        printf("No hay diálogos.\n");
        return;
    }
    Dialogue* d = dh->history;
    int idx = 1;
    while (d) {
        printf("Diálogo %d: Premisa: ", idx++);
        if (d->premisa) {
            for (int i = 0; i < d->premisa->num_bloques; i++)
                printf("%s ", d->premisa->b[i].block);
        }
        printf("\n  Hipótesis: ");
        if (d->hipotesis) {
            for (int i = 0; i < d->hipotesis->num_bloques; i++)
                printf("%s ", d->hipotesis->b[i].block);
        } else {
            printf("(ninguna)");
        }
        printf("\n  Creatividad: %.2f\n", d->creatividad);
        d = d->next;
    }
}

static void generate_hypothesis_from_last(const char* keyword) {
    if (!dh || !dh->history) {
        printf("No hay premisa previa.\n");
        return;
    }
    Dialogue* last = dh->history;
    if (!last->premisa) {
        printf("Premisa inválida.\n");
        return;
    }
    Oracion* hip = generate_hypothesis(last->premisa, last->patron, keyword);
    if (hip) {
        printf("Hipótesis generada: ");
        for (int i = 0; i < hip->num_bloques; i++)
            printf("%s ", hip->b[i].block);
        printf("\n");
        db_oracion_free(hip);
    }
}

void repl_loop(void) {
    dh = dh_load_from_db();
    if (!dh) dh = dh_create();

    char* line = NULL;
    size_t n = 0;
    printf("\nSistema Autónomo de Aprendizaje (REPL)\n");
    show_help();

    while (1) {
        printf("\n> ");
        if (getline(&line, &n, stdin) == -1) break;
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;

        if (strcmp(line, "salir") == 0) {
            printf("Guardando...\n");
            dh_save_all(dh);
            dh_free(dh);
            free(line);
            return;
        } else if (strcmp(line, "ayuda") == 0) {
            show_help();
        } else if (strcmp(line, "genera") == 0) {
            generate_response();
        } else if (strcmp(line, "estado") == 0) {
            show_stats();
        } else if (strcmp(line, "analiza") == 0) {
            analyze_relations();
        } else if (strcmp(line, "rnn entrenar") == 0) {
            train_rnn();
        } else if (strcmp(line, "rnn generar") == 0) {
            generate_rnn();
        } else if (strcmp(line, "dialogos") == 0) {
            show_dialogues();
        } else if (strncmp(line, "hipotesis ", 10) == 0) {
            generate_hypothesis_from_last(line + 10);
        } else {
            process_learning(line);
        }
    }
    free(line);
}*/
