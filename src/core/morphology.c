#include "morphology.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>

// ------------------------------------------------------------
// Listas de sufijos y palabras (se mantienen las originales)
// ------------------------------------------------------------
static const char* sufijos_sustantivo[] = {"ción", "dad", "tad", "sión", "aje", "ente", "ante", "or", "ora", "umbre", "ez", "eza", "ista", "ismo", "tud", "ambre"};
static const char* sufijos_verbo[] = {"ar", "er", "ir", "ando", "iendo", "aba", "ía", "aré", "eré", "iré", "aría", "ería", "iría", "aste", "iste", "ió", "aron", "ieron", "ado", "ido"};
static const char* sufijos_adjetivo[] = {"oso", "osa", "able", "ible", "ivo", "iva", "al", "il", "ble", "ante", "ista", "ario", "aria", "ero", "era", "dor", "dora", "nte"};
static const char* sufijos_adverbio[] = {"mente"};
static const char* sufijos_conjugados[] = {
    "o", "as", "a", "amos", "áis", "an", "o", "es", "e", "emos", "éis", "en",
    "o", "es", "e", "imos", "ís", "en", "é", "aste", "ó", "amos", "asteis", "aron",
    "í", "iste", "ió", "imos", "isteis", "ieron", "aba", "abas", "aba", "ábamos", "abais", "aban",
    "ía", "ías", "ía", "íamos", "íais", "ían", "aré", "arás", "ará", "aremos", "aréis", "arán",
    "eré", "erás", "erá", "eremos", "eréis", "erán", "iré", "irás", "irá", "iremos", "iréis", "irán",
    "aría", "arías", "aría", "aríamos", "aríais", "arían", "ería", "erías", "ería", "eríamos", "eríais", "erían",
    "iría", "irías", "iría", "iríamos", "iríais", "irían"
};

static const char* comunes_sustantivos[] = {
    "casa", "perro", "gato", "hombre", "mujer", "niño", "niña", "padre", "madre", "hermano",
    "hermana", "amigo", "amiga", "trabajo", "escuela", "ciudad", "país", "mundo", "vida", "día",
    "noche", "tiempo", "año", "mes", "semana", "hora", "minuto", "persona", "familia", "empresa",
    "producto", "servicio", "problema", "solución", "idea", "coche", "moto", "avión", "barco", "tren"
};
static const char* comunes_adjetivos[] = {
    "bueno", "buena", "malo", "mala", "grande", "pequeño", "pequeña", "nuevo", "nueva", "viejo",
    "vieja", "joven", "alto", "alta", "bajo", "baja", "largo", "larga", "corto", "corta",
    "fácil", "difícil", "rápido", "rápida", "lento", "lenta", "caliente", "frío", "fría", "feliz"
};
static const char* irregulares[] = {
    "ser", "ir", "haber", "estar", "tener", "hacer", "poder", "decir", "ver", "dar",
    "saber", "querer", "llegar", "pasar", "deber", "poner", "parecer", "quedar", "creer",
    "hablar", "llevar", "dejar", "seguir", "encontrar", "llamar", "venir", "pensar", "salir",
    "volver", "tomar", "conocer", "vivir", "sentir", "tratar", "mirar", "contar", "empezar"
};

// ------------------------------------------------------------
// Funciones auxiliares
// ------------------------------------------------------------
int ends_with(const char* palabra, const char* sufijo) {
    size_t lp = strlen(palabra);
    size_t ls = strlen(sufijo);
    if (lp < ls) return 0;
    return strcmp(palabra + lp - ls, sufijo) == 0;
}

static int ends_with_any(const char* palabra, const char* lista[], int n) {
    for (int i = 0; i < n; i++)
        if (ends_with(palabra, lista[i])) return 1;
    return 0;
}

static int is_in_list(const char* palabra, const char* lista[], int n) {
    for (int i = 0; i < n; i++)
        if (strcmp(palabra, lista[i]) == 0) return 1;
    return 0;
}

// ------------------------------------------------------------
// Funciones originales (sin cambios)
// ------------------------------------------------------------
bool is_noun(const char* palabra) {
    return ends_with_any(palabra, sufijos_sustantivo, sizeof(sufijos_sustantivo)/sizeof(sufijos_sustantivo[0]));
}
bool is_verb(const char* palabra) {
    return ends_with_any(palabra, sufijos_verbo, sizeof(sufijos_verbo)/sizeof(sufijos_verbo[0]));
}
bool is_conjugated_verb(const char* palabra) {
    return ends_with_any(palabra, sufijos_conjugados, sizeof(sufijos_conjugados)/sizeof(sufijos_conjugados[0]));
}
bool is_common_noun(const char* palabra) {
    return is_in_list(palabra, comunes_sustantivos, sizeof(comunes_sustantivos)/sizeof(comunes_sustantivos[0]));
}
bool is_common_adjective(const char* palabra) {
    return is_in_list(palabra, comunes_adjetivos, sizeof(comunes_adjetivos)/sizeof(comunes_adjetivos[0]));
}
bool is_adjective(const char* palabra) {
    return ends_with_any(palabra, sufijos_adjetivo, sizeof(sufijos_adjetivo)/sizeof(sufijos_adjetivo[0]));
}
bool is_adverb(const char* palabra) {
    return ends_with_any(palabra, sufijos_adverbio, sizeof(sufijos_adverbio)/sizeof(sufijos_adverbio[0]));
}
bool is_irregular_verb(const char* palabra) {
    return is_in_list(palabra, irregulares, sizeof(irregulares)/sizeof(irregulares[0]));
}

// ------------------------------------------------------------
// Plural y género (mejorados con excepciones)
// ------------------------------------------------------------
static const char* excepciones_plural[] = {"crisis", "martes", "paraguas", "lunes", "miércoles", "jueves", "viernes", "sábado", "domingo", "tórax", "fórceps", "virus", "atlas", "mes", "país"};
bool is_plural(const char* palabra) {
    for (int i = 0; i < sizeof(excepciones_plural)/sizeof(excepciones_plural[0]); i++)
        if (strcmp(palabra, excepciones_plural[i]) == 0) return false;
    size_t len = strlen(palabra);
    if (len < 2) return false;
    return (palabra[len-1] == 's');
}

static const char* excepciones_femenino[] = {"mapa", "día", "problema", "sistema", "idioma", "clima", "programa", "tema", "poema", "esquema"};
static const char* excepciones_masculino[] = {"mano", "radio", "moto", "foto"};
Genero detect_gender(const char* palabra) {
    for (int i = 0; i < sizeof(excepciones_femenino)/sizeof(excepciones_femenino[0]); i++)
        if (strcmp(palabra, excepciones_femenino[i]) == 0) return MASC;
    for (int i = 0; i < sizeof(excepciones_masculino)/sizeof(excepciones_masculino[0]); i++)
        if (strcmp(palabra, excepciones_masculino[i]) == 0) return FEME;

    const char* term_fem[] = {"a", "ción", "sión", "dad", "tad", "umbre", "eza", "iz", "triz"};
    if (ends_with_any(palabra, term_fem, sizeof(term_fem)/sizeof(term_fem[0])))
        return FEME;
    const char* term_masc[] = {"o", "l", "n", "r", "s", "ma", "ta", "pa", "aje"};
    if (ends_with_any(palabra, term_masc, sizeof(term_masc)/sizeof(term_masc[0])))
        return MASC;
    return NEUT;
}

// ------------------------------------------------------------
// Tiempo, persona, grado (sin cambios)
// ------------------------------------------------------------
Tiempo detect_tense(const char* palabra) {
    if (ends_with(palabra, "ó") || ends_with(palabra, "ió") || ends_with(palabra, "aba") ||
        ends_with(palabra, "ía") || ends_with(palabra, "aste") || ends_with(palabra, "iste") ||
        ends_with(palabra, "aron") || ends_with(palabra, "ieron") || ends_with(palabra, "ado") ||
        ends_with(palabra, "ido"))
        return PASS;
    if (ends_with(palabra, "aré") || ends_with(palabra, "eré") || ends_with(palabra, "iré") ||
        ends_with(palabra, "ará") || ends_with(palabra, "erá") || ends_with(palabra, "irá"))
        return FUTR;
    return PRES;
}
Persona detect_person(const char* palabra) {
    if (ends_with(palabra, "o") && !ends_with(palabra, "mos") && !ends_with(palabra, "ís") && !ends_with(palabra, "n"))
        return PRIM;
    if (ends_with(palabra, "as") || ends_with(palabra, "es") || ends_with(palabra, "ís"))
        return SEGU;
    if (ends_with(palabra, "a") || ends_with(palabra, "e"))
        return TERC;
    if (ends_with(palabra, "mos"))
        return PRIM;
    if (ends_with(palabra, "n"))
        return TERC;
    return NIN;
}
Grado detect_adjective_degree(const char* palabra) {
    if (ends_with(palabra, "ísimo") || ends_with(palabra, "érrimo") ||
        ends_with(palabra, "ísima") || ends_with(palabra, "érrima"))
        return SUPERLA;
    return POSIT;
}

// ------------------------------------------------------------
// Conversiones a texto (sin cambios)
// ------------------------------------------------------------
const char* tipo_a_texto(TipoPalabra tipo) {
    static const char* textos[] = {
        "Pronombre", "Artículo", "Adjetivo", "Sustantivo", "Verbo",
        "Pregunta", "Adverbio", "Sentencia", "Preposición", "Posesivo",
        "Relativo", "Numeral", "Conjunción", "Contracción", "Cuantitativo",
        "Determinante", "Fecha", "Indefinido"
    };
    return textos[tipo];
}
const char* tiempo_a_texto(Tiempo tiempo) {
    static const char* textos[] = {"Pasado", "Presente", "Futuro", "Indeterminado"};
    return textos[tiempo];
}
const char* genero_a_texto(Genero gen) {
    static const char* textos[] = {"Masculino", "Femenino", "Neutro"};
    return textos[gen];
}
const char* persona_a_texto(Persona per) {
    static const char* textos[] = {"Primera", "Segunda", "Tercera", "Ninguna"};
    return textos[per];
}
const char* grado_a_texto(Grado grado) {
    static const char* textos[] = {
        "Comparativo", "Superlativo", "Positivo", "Intensivo",
        "Interrogativo", "Negativo", "Relativo", "Cuantitativo", "Ninguno"
    };
    return textos[grado];
}

// Etiqueta inicial basada en reglas (para palabras no vistas)
TipoPalabra guess_initial_tag(const char* palabra) {
    if (is_verb(palabra) || is_irregular_verb(palabra))
        return VERB;
    if (is_noun(palabra) || is_common_noun(palabra))
        return SUST;
    if (is_adjective(palabra) || is_common_adjective(palabra))
        return ADJT;
    if (is_adverb(palabra))
        return ADV;
    // Palabras funcionales (se pueden expandir)
    static const char* preps[] = {"a", "ante", "bajo", "con", "de", "en", "para", "por", "sin", "sobre"};
    static const char* conjs[] = {"y", "o", "pero", "porque", "si", "aunque"};
    static const char* arts[] = {"el", "la", "los", "las", "un", "una"};
    for (int i = 0; i < sizeof(preps)/sizeof(preps[0]); i++)
        if (strcmp(palabra, preps[i]) == 0) return PREP;
    for (int i = 0; i < sizeof(conjs)/sizeof(conjs[0]); i++)
        if (strcmp(palabra, conjs[i]) == 0) return CONJ;
    for (int i = 0; i < sizeof(arts)/sizeof(arts[0]); i++)
        if (strcmp(palabra, arts[i]) == 0) return ART;
    return INDEFINIDO;
}

// Probabilidad P(tag | sufijo) basada en frecuencias precalculadas (offline)
// Esta tabla se puede generar a partir del corpus y guardar en un archivo.
// Aquí se incluye una versión simplificada con valores empíricos.
float get_suffix_prob(const char* palabra, TipoPalabra tag) {
    int len = strlen(palabra);
    float base_uncertainty = (len < 3) ? 0.01f : 0.05f;

    if (tag == SUST) {
        for (int i = 0; i < 16; i++)
            if (ends_with(palabra, sufijos_sustantivo[i])) return 0.85f;
        return base_uncertainty;
    }
    if (tag == VERB) {
        for (int i = 0; i < 20; i++)
            if (ends_with(palabra, sufijos_verbo[i])) return 0.90f;
        if (is_conjugated_verb(palabra)) return 0.80f;
        return base_uncertainty;
    }
    if (tag == ADJT) {
        for (int i = 0; i < 18; i++)
            if (ends_with(palabra, sufijos_adjetivo[i])) return 0.75f;
        return base_uncertainty;
    }
    if (tag == ADV) {
        for (int i = 0; i < 12; i++)
            if (ends_with(palabra, sufijos_adverbio[i])) return 0.70f;
        return base_uncertainty;
    }
    if (tag == ART) {
        const char* articulos[] = {"el", "la", "los", "las", "un", "una", "unos", "unas"};
        for (int i=0; i<8; i++) if (strcmp(palabra, articulos[i])==0) return 0.99f;
        return 0.05f;
    }
    if (tag == PREP) {
        const char* preps[] = {"a", "ante", "bajo", "con", "de", "en", "para", "por", "sin", "sobre"};
        for (int i=0; i<10; i++) if (strcmp(palabra, preps[i])==0) return 0.98f;
        return 0.05f;
    }
    if (tag == CONJ) {
        const char* conjs[] = {"y", "o", "pero", "porque", "si", "aunque"};
        for (int i=0; i<6; i++) if (strcmp(palabra, conjs[i])==0) return 0.97f;
        return 0.05f;
    }
    // Para PRON, etc., valor bajo
    return 0.001f;
}

// Estimación mediante embeddings (debe enlazar con la librería FastText)
// Por defecto, devuelve INDEFINIDO si no se ha inicializado.
static int emb_available = 0;
void emb_set_available(int available) { emb_available = available; }
TipoPalabra guess_by_embedding(const char* palabra) {
    // Se necesita acceso a las estadísticas globales. Para evitar dependencias,
    // se puede pasar NULL, y emb_infer_tag lo manejará.
    extern CorpusStats g_stats; // declarar extern (definida en corpus_stats.c)
    stats_ensure();             // asegurar inicialización
    return emb_infer_tag(palabra, &g_stats);
}
