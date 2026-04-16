#include "db_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

static sqlite3* db = NULL;

static void ensure_data_dir(const char* db_path) {
    char dir[512];
    strncpy(dir, db_path, sizeof(dir)-1);
    dir[sizeof(dir)-1] = '\0';
    char* last_slash = strrchr(dir, '/');
    if (last_slash) {
        *last_slash = '\0';
        struct stat st;
        if (stat(dir, &st) != 0) {
            #ifdef _WIN32
                mkdir(dir);
            #else
                mkdir(dir, 0755);
            #endif
        }
    }
}

bool db_init(const char* path) {
    ensure_data_dir(path);
    int rc = sqlite3_open(path, &db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Error abriendo BD: %s\n", sqlite3_errmsg(db));
        return false;
    }

    const char* sql =
        "CREATE TABLE IF NOT EXISTS palabras ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "palabra TEXT UNIQUE NOT NULL,"
        "significado TEXT,"
        "tipo INTEGER,"
        "cantidad INTEGER,"
        "tiempo INTEGER,"
        "genero INTEGER,"
        "grado INTEGER,"
        "persona INTEGER,"
        "num_relacionadas INTEGER DEFAULT 0,"
        "confianza REAL"
        ");"
        "CREATE TABLE IF NOT EXISTS relaciones ("
        "palabra_id INTEGER, relacionada_id INTEGER, valor REAL,"
        "FOREIGN KEY(palabra_id) REFERENCES palabras(id)"
        ");"
        "CREATE TABLE IF NOT EXISTS oraciones ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "clave_palabra TEXT, tipo_clave INTEGER, frecuencia REAL,"
        "tiempo_oracion INTEGER, num_bloques INTEGER"
        ");"
        "CREATE TABLE IF NOT EXISTS bloques ("
        "oracion_id INTEGER, posicion INTEGER, bloque_texto TEXT, tipo_palabra INTEGER,"
        "FOREIGN KEY(oracion_id) REFERENCES oraciones(id)"
        ");"
        "CREATE TABLE IF NOT EXISTS patrones ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "tipo_patron INTEGER, secuencia TEXT, frecuencia REAL DEFAULT 1.0"
        ");"
        "CREATE TABLE IF NOT EXISTS sentencias ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "oracion_id INTEGER, izq INTEGER, der INTEGER, bro INTEGER"
        ");"
        "CREATE TABLE IF NOT EXISTS dialogos ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "premisa_id INTEGER, hipotesis_id INTEGER, tipo_patron INTEGER,"
        "creatividad REAL, timestamp DATETIME DEFAULT CURRENT_TIMESTAMP"
        ");"
        "CREATE TABLE IF NOT EXISTS feedback ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "palabra TEXT, tipo_propuesto INTEGER, tipo_correcto INTEGER,"
        "acierto INTEGER, timestamp DATETIME DEFAULT CURRENT_TIMESTAMP"
        ");";

    char* errmsg = NULL;
    rc = sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Error creando tablas: %s\n", errmsg);
        sqlite3_free(errmsg);
        return false;
    }
    return true;
}

void db_close(void) {
    if (db) sqlite3_close(db);
    db = NULL;
}

sqlite3* db_get_handle(void) {
    return db;
}
