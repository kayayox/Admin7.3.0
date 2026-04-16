#include "db_pattern.h"
#include "db_manager.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void db_pattern_save(Patron* p) {
    sqlite3* db = db_get_handle();
    if (!db || !p) return;

    char seq_str[256] = {0};
    int pos = 0;
    for (int i = 0; i < MAX_PATRON_LEN && p->secuencia[i] != -1; i++) {
        pos += snprintf(seq_str + pos, sizeof(seq_str)-pos, "%d,", p->secuencia[i]);
    }
    if (pos > 0) seq_str[pos-1] = '\0';

    sqlite3_stmt* stmt;
    const char* sql_check = "SELECT id, frecuencia FROM patrones WHERE tipo_patron = ? AND secuencia = ?";
    sqlite3_prepare_v2(db, sql_check, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, p->tipo);
    sqlite3_bind_text(stmt, 2, seq_str, -1, SQLITE_STATIC);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        float freq = (float)sqlite3_column_double(stmt, 1);
        sqlite3_finalize(stmt);
        const char* sql_upd = "UPDATE patrones SET frecuencia = ? WHERE id = ?";
        sqlite3_prepare_v2(db, sql_upd, -1, &stmt, NULL);
        sqlite3_bind_double(stmt, 1, freq + 1.0f);
        sqlite3_bind_int(stmt, 2, id);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    } else {
        sqlite3_finalize(stmt);
        const char* sql_ins = "INSERT INTO patrones (tipo_patron, secuencia, frecuencia) VALUES (?,?,?)";
        sqlite3_prepare_v2(db, sql_ins, -1, &stmt, NULL);
        sqlite3_bind_int(stmt, 1, p->tipo);
        sqlite3_bind_text(stmt, 2, seq_str, -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 3, 1.0f);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
}

PatronList* db_pattern_load_all(void) {
    sqlite3* db = db_get_handle();
    if (!db) return NULL;

    PatronList* head = NULL;
    sqlite3_stmt* stmt;
    const char* sql = "SELECT tipo_patron, secuencia, frecuencia FROM patrones ORDER BY frecuencia DESC";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Patron* p = (Patron*)malloc(sizeof(Patron));
        p->tipo = sqlite3_column_int(stmt, 0);
        const char* seq_str = (const char*)sqlite3_column_text(stmt, 1);
        memset(p->secuencia, -1, sizeof(p->secuencia));
        char* dup = strdup(seq_str);
        char* token = strtok(dup, ",");
        int idx = 0;
        while (token && idx < MAX_PATRON_LEN) {
            p->secuencia[idx++] = atoi(token);
            token = strtok(NULL, ",");
        }
        free(dup);
        PatronList* node = (PatronList*)malloc(sizeof(PatronList));
        node->patron = p;
        node->sig = head;
        head = node;
    }
    sqlite3_finalize(stmt);
    return head;
}

static float sequence_similarity(TipoPalabra* a, int len_a, TipoPalabra* b, int len_b) {
    int max_len = len_a < len_b ? len_a : len_b;
    int matches = 0;
    for (int i = 0; i < max_len; i++) {
        if (a[i] == b[i]) matches++;
    }
    return (float)matches / (max_len > 0 ? max_len : 1);
}

Patron* db_pattern_find_match_copy(TipoPalabra* secuencia, int len, float* out_similitud) {
    PatronList* all = db_pattern_load_all();
    if (!all) {
        if (out_similitud) *out_similitud = 0.0f;
        return NULL;
    }

    Patron* best = NULL;
    float best_sim = 0.0f;
    PatronList* curr = all;
    while (curr) {
        int pat_len = 0;
        while (pat_len < MAX_PATRON_LEN && curr->patron->secuencia[pat_len] != -1) pat_len++;
        float sim = sequence_similarity(secuencia, len, curr->patron->secuencia, pat_len);
        if (sim > best_sim) {
            best_sim = sim;
            best = curr->patron;
        }
        curr = curr->sig;
    }
    if (out_similitud) *out_similitud = best_sim;

    Patron* copia = NULL;
    if (best) {
        copia = (Patron*)malloc(sizeof(Patron));
        memcpy(copia, best, sizeof(Patron));
    }
    db_pattern_list_free(all);
    return copia;
}

void db_pattern_list_free(PatronList* list) {
    PatronList* curr = list;
    while (curr) {
        PatronList* next = curr->sig;
        free(curr->patron);
        free(curr);
        curr = next;
    }
}
