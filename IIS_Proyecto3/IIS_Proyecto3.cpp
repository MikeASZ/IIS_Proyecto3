#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char* leer_linea_dinamica(const char* prompt, size_t* out_len) {
    const size_t CAP_INICIAL = 64;        /* Tamaño de arranque (pequeño para ver incrementos) */
    size_t cap = CAP_INICIAL;             /* Capacidad actual del buffer */
    size_t len = 0;                       /* Longitud usada (sin '\0') */
    int c;

    char* buf = (char*)malloc(cap);
    if (!buf) {
        printf_s("Error: no hay memoria.\n");
        return NULL;
    }

    if (prompt) printf_s("%s", prompt);

    /* Mostrar capacidad inicial (evidencia de memoria dinámica) */
    printf_s("[capacidad=%zu]\n", cap);

    while ((c = getchar()) != EOF) {
        if (c == '\r') continue;          /* Normaliza retornos de carro en Windows */
        if (c == '\n') break;             /* Fin de línea */

        if (len + 1 >= cap) {             /* +1 para el '\0' */
            size_t nueva_cap = (cap < 1024) ? (cap * 2) : (cap + cap / 2);
            char* tmp = (char*)realloc(buf, nueva_cap);
            if (!tmp) {
                printf_s("\nAviso: realloc fallo; se truncara la entrada.\n");
                break; /* buf sigue válido; cerramos entrada */
            }
            buf = tmp;
            cap = nueva_cap;
            printf_s("[capacidad aumentada a %zu]\n", cap); /* Evidencia del incremento */
        }

        buf[len++] = (char)c;
    }

    buf[len] = '\0';
    if (out_len) *out_len = len;
    return buf;
}

/* Muestra etiqueta y texto (buffer completo) */
void mostrar_texto(const char* etiqueta, const char* s) {
    printf_s("\n%s:\n", etiqueta);
    printf_s("%s\n", s ? s : "(null)");
}

/* Copia segura que asegura terminación (para pequeños usos internos) */
static void copiar_segmento(char* dst, size_t* pos, size_t* cap,
    const char* src, size_t n, const char* tag) {
    /* Crece con realloc si hace falta. tag se usa solo para mensajes de evidencia. */
    while (*pos + n + 1 > *cap) { /* +1 para '\0' */
        size_t nueva = (*cap < 1024) ? (*cap * 2) : (*cap + *cap / 2);
        char* tmp = (char*)realloc(dst, nueva);
        if (!tmp) {
            /* En caso extremo: escribimos lo que quepa y avisamos */
            size_t espacio = (*cap - *pos);
            size_t a_copiar = (n < (espacio ? espacio - 1 : 0)) ? n : (espacio ? espacio - 1 : 0);
            if (a_copiar > 0) {
                memcpy(dst + *pos, src, a_copiar);
                *pos += a_copiar;
            }
            dst[*pos] = '\0';
            printf_s("\nAviso: sin memoria en %s; resultado truncado.\n", tag ? tag : "construccion");
            return;
        }
        dst = tmp; /* ¡OJO!: el llamante DEBE usar el puntero actualizado que regresamos. */
        *cap = nueva;
        printf_s("[capacidad resultado aumentada a %zu]\n", *cap);
    }
    memcpy(dst + *pos, src, n);
    *pos += n;
    dst[*pos] = '\0';
}

/* Reemplaza TODAS las ocurrencias de 'find' por 'repl' en 'src', construyendo un buffer dinámico.
   - Devuelve nuevo buffer que DEBE liberarse con free().
   - out_len/out_reemplazos pueden ser NULL.
   - Imprime incrementos de capacidad al crecer durante la construcción del resultado. */
char* reemplazar_todo_dinamico(const char* src, const char* find, const char* repl,
    size_t* out_len, size_t* out_reemplazos) {
    if (!src) src = "";
    if (!find) find = "";
    if (!repl) repl = "";

    size_t nfind = strlen(find);
    size_t nrepl = strlen(repl);

    /* Si la búsqueda es vacía, devolvemos copia de src (sin cambios) */
    if (nfind == 0) {
        size_t n = strlen(src);
        char* out = (char*)malloc(n + 1);
        if (!out) { printf_s("Error: no hay memoria.\n"); return NULL; }
        memcpy(out, src, n + 1);
        if (out_len) *out_len = n;
        if (out_reemplazos) *out_reemplazos = 0;
        printf_s("\nAviso: texto a buscar vacio. No se realiza reemplazo.\n");
        return out;
    }

    /* Capacidad inicial del resultado (chica para evidenciar increments) */
    size_t cap = 64, pos = 0, reemplazos = 0;
    char* out = (char*)malloc(cap);
    if (!out) { printf_s("Error: no hay memoria.\n"); return NULL; }
    out[0] = '\0';
    printf_s("[capacidad resultado=%zu]\n", cap);

    const char* p = src;
    const char* hit;
    while ((hit = strstr(p, find)) != NULL) {
        /* Copiar tramo previo [p, hit) */
        size_t tramo = (size_t)(hit - p);
        copiar_segmento(out, &pos, &cap, p, tramo, "tramo-previo");
        p = hit + nfind;

        /* Copiar 'repl' */
        copiar_segmento(out, &pos, &cap, repl, nrepl, "reemplazo");
        ++reemplazos;
    }

    /* Copiar tramo final restante */
    copiar_segmento(out, &pos, &cap, p, strlen(p), "tramo-final");

    if (out_len) *out_len = pos;
    if (out_reemplazos) *out_reemplazos = reemplazos;

    if (reemplazos == 0) {
        printf_s("\nNota: no se encontraron ocurrencias de \"%s\".\n", find);
    }
    return out;
}

int main(void) {
    /* 1) Llenado por función: texto original, texto a buscar y a reemplazar (buffers dinámicos) */
    size_t len_orig = 0, len_buscar = 0, len_reempl = 0;
    char* original = leer_linea_dinamica("Ingrese el TEXTO (fin con Enter): ", &len_orig);
    if (!original) return 1;

    mostrar_texto("Texto original (buffer)", original);

    char* buscar = leer_linea_dinamica("\nTexto a buscar: ", &len_buscar);
    if (!buscar) { free(original); return 1; }
    mostrar_texto("Mostrando texto a buscar", buscar);

    char* reemplazar = leer_linea_dinamica("Texto a reemplazar: ", &len_reempl);
    if (!reemplazar) { free(original); free(buscar); return 1; }
    mostrar_texto("Mostrando texto a reemplazar", reemplazar);

    /* 2) Reemplazo con memoria dinámica, mostrando incrementos del buffer resultado */
    size_t len_final = 0, num_reemp = 0;
    char* final = reemplazar_todo_dinamico(original, buscar, reemplazar, &len_final, &num_reemp);
    if (!final) { free(original); free(buscar); free(reemplazar); return 1; }

    /* 3) Mostrar resultados requeridos */
    printf_s("\nResumen de longitudes:\n");
    printf_s(" - Longitud original : %zu chars\n", len_orig);
    printf_s(" - Longitud buscar   : %zu chars\n", len_buscar);
    printf_s(" - Longitud reemplazo: %zu chars\n", len_reempl);
    printf_s(" - Longitud final    : %zu chars\n", len_final);
    printf_s(" - Reemplazos hechos : %zu\n", num_reemp);

    mostrar_texto("\nTexto final", final);

    /* 4) Liberar memoria dinámica */
    free(original);
    free(buscar);
    free(reemplazar);
    free(final);

    return 0;
}
