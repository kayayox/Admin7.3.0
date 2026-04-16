#include "db_sentence.h"
#include "db_manager.h"
#include "../dialogue/pattern.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

Oracion* db_oracion_from_words(Word* words, int num_words) {
    if (!words || num_words <= 0) return NULL;
    Oracion* o = (Oracion*)calloc(1, sizeof(Oracion));
    if (!o) return NULL;

    int idx = 0;
    while (idx < num_words && idx < MAX_BLOQUES) {
        strncpy(o->b[idx].block, words[idx].palabra, WORD_LENGTH-1);
        o->b[idx].block[WORD_LENGTH-1] = '\0';
        o->b[idx].typo_b = words[idx].tipo;
        if (words[idx].tipo == VERB && o->tim == INDETERMINADO)
            o->tim = words[idx].tiempo;
        if (words[idx].tipo == SUST && o->clave.typo_b != SUST) {
            strcpy(o->clave.block, words[idx].palabra);
            o->clave.typo_b = SUST;
            o->frecuencia = 1.0f;
        }
        idx++;
    }
    o->num_bloques = idx;

    if (o->clave.typo_b != SUST) {
        for (int i = 0; i < o->num_bloques; i++) {
            if (o->b[i].typo_b == VERB) {
                strcpy(o->clave.block, o->b[i].block);
                o->clave.typo_b = VERB;
                o->frecuencia = 1.2f;
                break;
            }
        }
    }
    return o;
}

int db_oracion_save(Oracion* o) {
    sqlite3* db = db_get_handle();
    if (!db || !o) return -1;

    // Evitar duplicados
    Oracion* existente = db_oracion_load_by_key(o->clave.block, o->clave.typo_b);
    if (existente) {
        sqlite3_stmt* upd;
        const char* sql_upd = "UPDATE oraciones SET frecuencia = frecuencia + ? WHERE id = ?";
        sqlite3_prepare_v2(db, sql_upd, -1, &upd, NULL);
        sqlite3_bind_double(upd, 1, o->frecuencia);
        sqlite3_bind_int(upd, 2, existente->id);
        sqlite3_step(upd);
        sqlite3_finalize(upd);
        int id = existente->id;
        db_oracion_free(existente);
        return id;
    }

    sqlite3_stmt* stmt;
    const char* sql_ins = "INSERT INTO oraciones (clave_palabra, tipo_clave, frecuencia, tiempo_oracion, num_bloques) VALUES (?,?,?,?,?)";
    sqlite3_prepare_v2(db, sql_ins, -1, &stmt, NULL);
    sqlite3_bind_text(stmt, 1, o->clave.block, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, o->clave.typo_b);
    sqlite3_bind_double(stmt, 3, o->frecuencia);
    sqlite3_bind_int(stmt, 4, o->tim);
    sqlite3_bind_int(stmt, 5, o->num_bloques);
    sqlite3_step(stmt);
    int id = sqlite3_last_insert_rowid(db);
    sqlite3_finalize(stmt);
    o->id = id;

    const char* sql_bloque = "INSERT INTO bloques (oracion_id, posicion, bloque_texto, tipo_palabra) VALUES (?,?,?,?)";
    for (int i = 0; i < o->num_bloques; i++) {
        sqlite3_prepare_v2(db, sql_bloque, -1, &stmt, NULL);
        sqlite3_bind_int(stmt, 1, id);
        sqlite3_bind_int(stmt, 2, i);
        sqlite3_bind_text(stmt, 3, o->b[i].block, -1, SQLITE_STATIC);
        sqlite3_bind_int(stmt, 4, o->b[i].typo_b);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
    return id;
}

Oracion* db_oracion_load_by_id(int id) {
    sqlite3* db = db_get_handle();
    if (!db || id <= 0) return NULL;

    sqlite3_stmt* stmt;
    const char* sql = "SELECT clave_palabra, tipo_clave, frecuencia, tiempo_oracion, num_bloques FROM oraciones WHERE id = ?";
    sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, id);
    if (sqlite3_step(stmt) != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return NULL;
    }
    Oracion* o = (Oracion*)malloc(sizeof(Oracion));
    o->id = id;
    strcpy(o->clave.block, (const char*)sqlite3_column_text(stmt, 0));
    o->clave.typo_b = sqlite3_column_int(stmt, 1);
    o->frecuencia = (float)sqlite3_column_double(stmt, 2);
    o->tim = sqlite3_column_int(stmt, 3);
    o->num_bloques = sqlite3_column_int(stmt, 4);
    sqlite3_finalize(stmt);

    const char* sql_bloques = "SELECT bloque_texto, tipo_palabra FROM bloques WHERE oracion_id = ? ORDER BY posicion";
    sqlite3_prepare_v2(db, sql_bloques, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, id);
    int idx = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && idx < MAX_BLOQUES) {
        strncpy(o->b[idx].block, (const char*)sqlite3_column_text(stmt, 0), WORD_LENGTH-1);
        o->b[idx].block[WORD_LENGTH-1] = '\0';
        o->b[idx].typo_b = sqlite3_column_int(stmt, 1);
        idx++;
    }
    sqlite3_finalize(stmt);
    return o;
}

Oracion* db_oracion_load_by_key(const char* clave, TipoPalabra tipo) {
    sqlite3* db = db_get_handle();
    if (!db || !clave) return NULL;

    sqlite3_stmt* stmt;
    const char* sql = "SELECT id, frecuencia, tiempo_oracion, num_bloques FROM oraciones WHERE clave_palabra = ? AND tipo_clave = ? LIMIT 1";
    sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    sqlite3_bind_text(stmt, 1, clave, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, tipo);
    if (sqlite3_step(stmt) != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return NULL;
    }
    int id = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return db_oracion_load_by_id(id);
}

void db_oracion_free(Oracion* o) {
    free(o);
}
