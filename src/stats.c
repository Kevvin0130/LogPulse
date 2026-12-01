#include "stats.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/*
 * Busca una entrada existente.
 * Si no existe, la crea.
 */
static int buscar_o_crear(
    StatEntry entradas[],
    int *cantidad,
    const char *nombre
) {
    for (int i = 0; i < *cantidad; i++) {
        if (strcmp(entradas[i].nombre, nombre) == 0) {
            return i;
        }
    }

    if (*cantidad >= MAX_STATS_ENTRIES) {
        return -1;
    }

    int indice = *cantidad;

    snprintf(
        entradas[indice].nombre,
        sizeof(entradas[indice].nombre),
        "%s",
        nombre
    );

    entradas[indice].cantidad = 0;
    entradas[indice].latencia_total = 0.0;

    (*cantidad)++;

    return indice;
}

/*
 * Inicializa todas las estadísticas en cero.
 */
void stats_init(Stats *stats) {
    if (stats == NULL) {
        return;
    }

    memset(stats, 0, sizeof(Stats));
}

/*
 * Recibe un registro válido y actualiza
 * las estadísticas generales, IP y URL.
 */
void stats_update(Stats *stats, const LogEntry *registro) {

    if (stats == NULL || registro == NULL) {
        return;
    }

    stats->total_requests++;

    /* Clasificación de códigos HTTP */

    if (registro->status >= 200 && registro->status < 300) {
        stats->status_2xx++;
    }
    else if (registro->status >= 300 && registro->status < 400) {
        stats->status_3xx++;
    }
    else if (registro->status >= 400 && registro->status < 500) {
        stats->status_4xx++;
    }
    else if (registro->status >= 500 && registro->status < 600) {
        stats->status_5xx++;
    }
    else {
        stats->status_otros++;
    }

    /* Acumulación de bytes y latencia */

    stats->total_bytes += (unsigned long)registro->bytes;
    stats->latencia_total += registro->latencia;

    /* Estadísticas por IP */

    int indice_ip = buscar_o_crear(
        stats->ips,
        &stats->cantidad_ips,
        registro->ip
    );

    if (indice_ip >= 0) {
        stats->ips[indice_ip].cantidad++;
    }

    /* Estadísticas por URL */

    int indice_url = buscar_o_crear(
        stats->urls,
        &stats->cantidad_urls,
        registro->url
    );

    if (indice_url >= 0) {
        stats->urls[indice_url].cantidad++;
        stats->urls[indice_url].latencia_total += registro->latencia;
    }
}

/*
 * Comparador para ordenar por cantidad.
 * Mayor cantidad primero.
 */
static int comparar_cantidad(const void *a, const void *b) {

    const StatEntry *e1 = a;
    const StatEntry *e2 = b;

    if (e1->cantidad < e2->cantidad) return 1;
    if (e1->cantidad > e2->cantidad) return -1;

    return strcmp(e1->nombre, e2->nombre);
}

/*
 * Comparador para ordenar URLs por latencia promedio.
 */
static int comparar_latencia(const void *a, const void *b) {

    const StatEntry *e1 = a;
    const StatEntry *e2 = b;

    double promedio1 = e1->latencia_total / e1->cantidad;
    double promedio2 = e2->latencia_total / e2->cantidad;

    if (promedio1 < promedio2) return 1;
    if (promedio1 > promedio2) return -1;

    return strcmp(e1->nombre, e2->nombre);
}

/*
 * Imprime las N entradas más frecuentes.
 */
static void imprimir_top(
    const char *titulo,
    const StatEntry entradas[],
    int cantidad
) {
    StatEntry copia[MAX_STATS_ENTRIES];

    memcpy(copia, entradas, sizeof(StatEntry) * cantidad);

    qsort(
        copia,
        cantidad,
        sizeof(StatEntry),
        comparar_cantidad
    );

    printf("\n%s\n", titulo);

    int limite = cantidad < TOP_N ? cantidad : TOP_N;

    for (int i = 0; i < limite; i++) {
        printf(
            "%2d. %-40s %lu peticiones\n",
            i + 1,
            copia[i].nombre,
            copia[i].cantidad
        );
    }

    if (limite == 0) {
        printf("Sin datos.\n");
    }
}

/*
 * Imprime las URLs con mayor latencia promedio.
 */
static void imprimir_top_lentas(
    const StatEntry entradas[],
    int cantidad
) {
    StatEntry copia[MAX_STATS_ENTRIES];

    memcpy(copia, entradas, sizeof(StatEntry) * cantidad);

    qsort(
        copia,
        cantidad,
        sizeof(StatEntry),
        comparar_latencia
    );

    printf("\nTOP %d URL CON MAYOR LATENCIA PROMEDIO\n", TOP_N);

    int limite = cantidad < TOP_N ? cantidad : TOP_N;

    for (int i = 0; i < limite; i++) {

        double promedio =
            copia[i].latencia_total / copia[i].cantidad;

        printf(
            "%2d. %-40s %.3f segundos (%lu peticiones)\n",
            i + 1,
            copia[i].nombre,
            promedio,
            copia[i].cantidad
        );
    }

    if (limite == 0) {
        printf("Sin datos.\n");
    }
}

/*
 * Imprime el resumen general.
 */
void stats_print(const Stats *stats) {

    if (stats == NULL) {
        return;
    }

    printf("\n");
    printf("========================================\n");
    printf("          REPORTE DE LOGPULSE\n");
    printf("========================================\n");

    printf("\nRESUMEN GENERAL\n");

    printf("Total de peticiones: %lu\n", stats->total_requests);

    printf("Respuestas 2xx: %lu\n", stats->status_2xx);
    printf("Respuestas 3xx: %lu\n", stats->status_3xx);
    printf("Respuestas 4xx: %lu\n", stats->status_4xx);
    printf("Respuestas 5xx: %lu\n", stats->status_5xx);
    printf("Otros estados: %lu\n", stats->status_otros);

    printf("Total de bytes: %lu\n", stats->total_bytes);

    if (stats->total_requests > 0) {

        double promedio =
            stats->latencia_total / stats->total_requests;

        printf(
            "Latencia promedio general: %.3f segundos\n",
            promedio
        );
    }

    printf(
        "Registros invalidos: %lu\n",
        stats->registros_invalidos
    );

    imprimir_top(
        "TOP 10 IP CON MAS PETICIONES",
        stats->ips,
        stats->cantidad_ips
    );

    imprimir_top(
        "TOP 10 URL MAS SOLICITADAS",
        stats->urls,
        stats->cantidad_urls
    );

    imprimir_top_lentas(
        stats->urls,
        stats->cantidad_urls
    );

    printf("\n========================================\n");
}
