#include "db_word.h"
#include "db_manager.h"
#include <string.h>
#include <stdio.h>

bool db_word_get(const char* palabra, Word* destino) {
    sqlite3* db = db_get_handle();
    if (!db || !palabra || !destino) return false;

    sqlite3_stmt* stmt;
    const char* sql = "SELECT significado, tipo, cantidad, tiempo, genero, grado, persona, num_relacionadas, confianza FROM palabras WHERE palabra = ?";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    sqlite3_bind_text(stmt, 1, palabra, -1, SQLITE_STATIC);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        strncpy(destino->significado, (const char*)sqlite3_column_text(stmt, 0), 255);
        destino->significado[255] = '\0';
        destino->tipo = sqlite3_column_int(stmt, 1);
        destino->cantidad = sqlite3_column_int(stmt, 2);
        destino->tiempo = sqlite3_column_int(stmt, 3);
        destino->genero = sqlite3_column_int(stmt, 4);
        destino->grado = sqlite3_column_int(stmt, 5);
        destino->persona = sqlite3_column_int(stmt, 6);
        destino->num_relacionadas = sqlite3_column_int(stmt, 7);
        destino->confianza = (float)sqlite3_column_double(stmt, 8);
        strcpy(destino->palabra, palabra);
        sqlite3_finalize(stmt);
        return true;
    }
    sqlite3_finalize(stmt);
    return false;
}

void db_word_save(Word* w) {
    sqlite3* db = db_get_handle();
    if (!db || !w) return;

    sqlite3_stmt* stmt;
    const char* sql_check = "SELECT id FROM palabras WHERE palabra = ?";
    sqlite3_prepare_v2(db, sql_check, -1, &stmt, NULL);
    sqlite3_bind_text(stmt, 1, w->palabra, -1, SQLITE_STATIC);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        sqlite3_finalize(stmt);
        const char* sql_upd = "UPDATE palabras SET significado=?, tipo=?, cantidad=?, tiempo=?, genero=?, grado=?, persona=?, num_relacionadas=?, confianza=? WHERE palabra=?";
        sqlite3_prepare_v2(db, sql_upd, -1, &stmt, NULL);
        sqlite3_bind_text(stmt, 1, w->significado, -1, SQLITE_STATIC);
        sqlite3_bind_int(stmt, 2, w->tipo);
        sqlite3_bind_int(stmt, 3, w->cantidad);
        sqlite3_bind_int(stmt, 4, w->tiempo);
        sqlite3_bind_int(stmt, 5, w->genero);
        sqlite3_bind_int(stmt, 6, w->grado);
        sqlite3_bind_int(stmt, 7, w->persona);
        sqlite3_bind_int(stmt, 8, w->num_relacionadas);
        sqlite3_bind_double(stmt, 9, w->confianza);
        sqlite3_bind_text(stmt, 10, w->palabra, -1, SQLITE_STATIC);
        sqlite3_step(stmt);
    } else {
        sqlite3_finalize(stmt);
        const char* sql_ins = "INSERT INTO palabras (palabra, significado, tipo, cantidad, tiempo, genero, grado, persona, num_relacionadas, confianza) VALUES (?,?,?,?,?,?,?,?,?,?)";
        sqlite3_prepare_v2(db, sql_ins, -1, &stmt, NULL);
        sqlite3_bind_text(stmt, 1, w->palabra, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, w->significado, -1, SQLITE_STATIC);
        sqlite3_bind_int(stmt, 3, w->tipo);
        sqlite3_bind_int(stmt, 4, w->cantidad);
        sqlite3_bind_int(stmt, 5, w->tiempo);
        sqlite3_bind_int(stmt, 6, w->genero);
        sqlite3_bind_int(stmt, 7, w->grado);
        sqlite3_bind_int(stmt, 8, w->persona);
        sqlite3_bind_int(stmt, 9, w->num_relacionadas);
        sqlite3_bind_double(stmt, 10, w->confianza);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}
