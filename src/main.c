#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <time.h>
#include "db/db_manager.h"
#include "reasoning/reasoning.h"
#include "nlp/corpus_stats.h"
#include "../config.h"

int main(void) {
    setlocale(LC_ALL, "es_ES.UTF-8");
    srand((unsigned int)time(NULL));

    stats_ensure();
    if (!db_init(DB_PATH)) {
        fprintf(stderr, "Error: No se pudo inicializar la base de datos en '%s'\n", DB_PATH);
        return 1;
    }

    reasoning_init();   // Carga diálogos y modelo RNN si existe
    repl_loop();        // Bucle principal
    reasoning_shutdown();
    db_close();

    return 0;
}
/*#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <time.h>
#include "db/db_manager.h"
#include "reasoning/reasoning.h"
#include "nlp/corpus_stats.h"
#include "../config.h"

int main(void) {
    setlocale(LC_ALL, "es_ES.UTF-8");
    srand((unsigned int)time(NULL));

    stats_ensure();
    if (!db_init(DB_PATH)) {
        fprintf(stderr, "Error: No se pudo inicializar la base de datos en '%s'\n", DB_PATH);
        return 1;
    }

    repl_loop();

    db_close();
    return 0;
}*/
