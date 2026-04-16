#ifndef REASONING_H
#define REASONING_H

#include "../../config.h"

// Inicializa el subsistema de razonamiento (carga diálogos, etc.)
void reasoning_init(void);

// Libera recursos del subsistema
void reasoning_shutdown(void);

// Bucle principal de interacción (REPL)
void repl_loop(void);

// Ejecuta mantenimiento de base de datos (depuración)
void run_db_maintenance(void);

#endif
