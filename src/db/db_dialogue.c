#include "db_dialogue.h"
#include "db_manager.h"
#include "../dialogue/dialogue.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void db_dialogue_save(int premisa_id, int hipotesis_id, TipoPatron patron, float creatividad) {
    sqlite3* db = db_get_handle();
    if (!db) return;

    // Verificar si ya existe un diálogo idéntico
    sqlite3_stmt* check;
    const char* sql_check = "SELECT id FROM dialogos WHERE premisa_id = ? AND hipotesis_id = ? AND tipo_patron = ? AND creatividad = ?";
    sqlite3_prepare_v2(db, sql_check, -1, &check, NULL);
    sqlite3_bind_int(check, 1, premisa_id);
    sqlite3_bind_int(check, 2, hipotesis_id);
    sqlite3_bind_int(check, 3, patron);
    sqlite3_bind_double(check, 4, creatividad);

    if (sqlite3_step(check) == SQLITE_ROW) {
        // Ya existe, no hacer nada
        sqlite3_finalize(check);
        return;
    }
    sqlite3_finalize(check);

    // Insertar nuevo diálogo
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO dialogos (premisa_id, hipotesis_id, tipo_patron, creatividad) VALUES (?,?,?,?)";
    sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, premisa_id);
    sqlite3_bind_int(stmt, 2, hipotesis_id);
    sqlite3_bind_int(stmt, 3, patron);
    sqlite3_bind_double(stmt, 4, creatividad);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

void db_feedback_register(const char* palabra, TipoPalabra propuesto, TipoPalabra correcto, int acierto) {
    sqlite3* db = db_get_handle();
    if (!db) return;

    // Verificar si ya existe un feedback idéntico
    sqlite3_stmt* check;
    const char* sql_check = "SELECT id FROM feedback WHERE palabra = ? AND tipo_propuesto = ? AND tipo_correcto = ? AND acierto = ?";
    sqlite3_prepare_v2(db, sql_check, -1, &check, NULL);
    sqlite3_bind_text(check, 1, palabra, -1, SQLITE_STATIC);
    sqlite3_bind_int(check, 2, propuesto);
    sqlite3_bind_int(check, 3, correcto);
    sqlite3_bind_int(check, 4, acierto);

    if (sqlite3_step(check) == SQLITE_ROW) {
        // Ya existe, no hacer nada
        sqlite3_finalize(check);
        return;
    }
    sqlite3_finalize(check);

    // Insertar nuevo feedback
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO feedback (palabra, tipo_propuesto, tipo_correcto, acierto) VALUES (?,?,?,?)";
    sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    sqlite3_bind_text(stmt, 1, palabra, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, propuesto);
    sqlite3_bind_int(stmt, 3, correcto);
    sqlite3_bind_int(stmt, 4, acierto);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

char** db_build_corpus(int* out_len) {
    sqlite3* db = db_get_handle();
    if (!db) { *out_len = 0; return NULL; }
    sqlite3_stmt* stmt;
    const char* sql = "SELECT bloque_texto FROM bloques ORDER BY oracion_id, posicion";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        *out_len = 0; return NULL;
    }
    int capacity = 256;
    char** words = (char**)malloc(capacity * sizeof(char*));
    int idx = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (idx >= capacity) {
            capacity *= 2;
            words = (char**)realloc(words, capacity * sizeof(char*));
        }
        const char* word = (const char*)sqlite3_column_text(stmt, 0);
        words[idx] = strdup(word);
        idx++;
    }
    sqlite3_finalize(stmt);
    *out_len = idx;
    return words;
}

DialogueHistory* db_dialogue_load_history(void) {
    DialogueHistory* dh = dh_create();
    sqlite3* db = db_get_handle();
    if (!db) return dh;
    sqlite3_stmt* stmt;
    const char* sql = "SELECT id, premisa_id, hipotesis_id, tipo_patron, creatividad FROM dialogos ORDER BY timestamp";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return dh;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int premisa_id = sqlite3_column_int(stmt, 1);
        int hipotesis_id = sqlite3_column_int(stmt, 2);
        Oracion* premisa = (premisa_id > 0) ? db_oracion_load_by_id(premisa_id) : NULL;
        Oracion* hipotesis = (hipotesis_id > 0) ? db_oracion_load_by_id(hipotesis_id) : NULL;
        Patron* patron = (Patron*)malloc(sizeof(Patron));
        patron->tipo = clasificar_oracion(premisa->b,premisa->num_bloques);
        memset(patron->secuencia, -1, sizeof(patron->secuencia));
        float creat = compute_creativity(premisa, hipotesis, patron);
        dh_add_dialogue(dh, premisa, hipotesis, patron, creat);
    }
    sqlite3_finalize(stmt);
    return dh;
}
