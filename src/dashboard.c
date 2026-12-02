#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ncurses.h>
#include <time.h>

#include "parser.h"
#include "stats.h"

#define TOP_MOSTRAR 8

/*
 * Comparar entradas por cantidad descendente.
 */
int comparar_cantidad(const void *a, const void *b) {

    const StatEntry *x = a;
    const StatEntry *y = b;

    if (x->cantidad < y->cantidad) return 1;
    if (x->cantidad > y->cantidad) return -1;

    return 0;
}

/*
 * Comparar URLs por latencia promedio descendente.
 */
int comparar_latencia_promedio(const void *a, const void *b) {

    const StatEntry *x = a;
    const StatEntry *y = b;

    double promedio_x = 0.0;
    double promedio_y = 0.0;

    if (x->cantidad > 0) {
        promedio_x = x->latencia_total / x->cantidad;
    }

    if (y->cantidad > 0) {
        promedio_y = y->latencia_total / y->cantidad;
    }

    if (promedio_x < promedio_y) return 1;
    if (promedio_x > promedio_y) return -1;

    return 0;
}

/*
 * Carga nuevamente las estadisticas desde el archivo.
 */
int cargar_estadisticas(const char *ruta, Stats *stats) {

    FILE *archivo = fopen(ruta, "r");

    if (archivo == NULL) {
        return -1;
    }

    stats_init(stats);

    char *linea = NULL;
    size_t capacidad = 0;

    ssize_t longitud;

    LogEntry registro;

    while ((longitud = getline(&linea, &capacidad, archivo)) != -1) {

        if (longitud == 0) {
            continue;
        }

        if (parse_log_line(linea, &registro) != 0) {

            stats_update(stats, &registro);

        } else {

            stats->registros_invalidos++;
        }
    }

    free(linea);

    fclose(archivo);

    return 0;
}

/*
 * Exporta las estadisticas a CSV.
 */
int exportar_csv(const Stats *stats) {

    FILE *archivo = fopen("results/dashboard_export.csv", "w");

    if (archivo == NULL) {
        return -1;
    }

    fprintf(archivo, "Metrica,Valor\n");

    fprintf(archivo, "Solicitudes,%lu\n",
            stats->total_requests);

    fprintf(archivo, "HTTP_2xx,%lu\n",
            stats->status_2xx);

    fprintf(archivo, "HTTP_3xx,%lu\n",
            stats->status_3xx);

    fprintf(archivo, "HTTP_4xx,%lu\n",
            stats->status_4xx);

    fprintf(archivo, "HTTP_5xx,%lu\n",
            stats->status_5xx);

    fprintf(archivo, "Otros_HTTP,%lu\n",
            stats->status_otros);

    fprintf(archivo, "Bytes,%lld\n",
            (long long)stats->total_bytes);

    fprintf(archivo, "Registros_invalidos,%lu\n",
            stats->registros_invalidos);

    fprintf(archivo, "\nTop_IP,Cantidad\n");

    StatEntry ips[MAX_STATS_ENTRIES];

    memcpy(ips, stats->ips,
           stats->cantidad_ips * sizeof(StatEntry));

    qsort(ips, stats->cantidad_ips,
          sizeof(StatEntry), comparar_cantidad);

    size_t cantidad_ips = stats->cantidad_ips;

    if (cantidad_ips > TOP_N) {
        cantidad_ips = TOP_N;
    }

    for (size_t i = 0; i < cantidad_ips; i++) {

        fprintf(archivo, "\"%s\",%lu\n",
                ips[i].nombre,
                ips[i].cantidad);
    }

    fprintf(archivo, "\nTop_URL,Cantidad\n");

    StatEntry urls[MAX_STATS_ENTRIES];

    memcpy(urls, stats->urls,
           stats->cantidad_urls * sizeof(StatEntry));

    qsort(urls, stats->cantidad_urls,
          sizeof(StatEntry), comparar_cantidad);

    size_t cantidad_urls = stats->cantidad_urls;

    if (cantidad_urls > TOP_N) {
        cantidad_urls = TOP_N;
    }

    for (size_t i = 0; i < cantidad_urls; i++) {

        fprintf(archivo, "\"%s\",%lu\n",
                urls[i].nombre,
                urls[i].cantidad);
    }

    fclose(archivo);

    return 0;
}

/*
 * Dibuja el dashboard.
 */
void dibujar_dashboard(
    const Stats *stats,
    double solicitudes_segundo,
    const char *ruta,
    int pausado
) {

    clear();

    box(stdscr, 0, 0);

    mvprintw(1, 2, "LOGPULSE - DASHBOARD");

    mvprintw(2, 2, "Archivo: %s", ruta);

    mvprintw(3, 2, "Estado: %s",
             pausado ? "PAUSADO" : "ACTIVO");

    mvprintw(4, 2, "q: salir | p: pausar | e: exportar CSV");

    /*
     * Resumen general.
     */
    mvprintw(6, 2, "=== RESUMEN GENERAL ===");

    mvprintw(7, 2, "Solicitudes: %lu",
             stats->total_requests);

    mvprintw(8, 2, "Solicitudes/segundo: %.2f",
             solicitudes_segundo);

    mvprintw(9, 2, "Bytes: %lld",
             (long long)stats->total_bytes);

    mvprintw(10, 2, "Registros invalidos: %lu",
             stats->registros_invalidos);

    /*
     * Codigos HTTP.
     */
    mvprintw(6, 42, "=== CODIGOS HTTP ===");

    mvprintw(7, 42, "2xx: %lu",
             stats->status_2xx);

    mvprintw(8, 42, "3xx: %lu",
             stats->status_3xx);

    mvprintw(9, 42, "4xx: %lu",
             stats->status_4xx);

    mvprintw(10, 42, "5xx: %lu",
             stats->status_5xx);

    mvprintw(11, 42, "Otros: %lu",
             stats->status_otros);

    /*
     * Top IP.
     */
    mvprintw(13, 2, "=== TOP IP ===");

    StatEntry ips[MAX_STATS_ENTRIES];

    memcpy(ips, stats->ips,
           stats->cantidad_ips * sizeof(StatEntry));

    qsort(ips, stats->cantidad_ips,
          sizeof(StatEntry), comparar_cantidad);

    size_t cantidad_ips = stats->cantidad_ips;

    if (cantidad_ips > TOP_MOSTRAR) {
        cantidad_ips = TOP_MOSTRAR;
    }

    for (size_t i = 0; i < cantidad_ips; i++) {

        mvprintw(14 + (int)i, 2,
                 "%2zu. %-24.24s %lu",
                 i + 1,
                 ips[i].nombre,
                 ips[i].cantidad);
    }

    /*
     * Top URLs.
     */
    mvprintw(13, 42, "=== TOP URL ===");

    StatEntry urls[MAX_STATS_ENTRIES];

    memcpy(urls, stats->urls,
           stats->cantidad_urls * sizeof(StatEntry));

    qsort(urls, stats->cantidad_urls,
          sizeof(StatEntry), comparar_cantidad);

    size_t cantidad_urls = stats->cantidad_urls;

    if (cantidad_urls > TOP_MOSTRAR) {
        cantidad_urls = TOP_MOSTRAR;
    }

    for (size_t i = 0; i < cantidad_urls; i++) {

        mvprintw(14 + (int)i, 42,
                 "%2zu. %-32.32s %lu",
                 i + 1,
                 urls[i].nombre,
                 urls[i].cantidad);
    }

    /*
     * URLs mas lentas.
     */
    mvprintw(23, 2, "=== URLS MAS LENTAS (PROMEDIO) ===");

    StatEntry lentas[MAX_STATS_ENTRIES];

    memcpy(lentas, stats->urls,
           stats->cantidad_urls * sizeof(StatEntry));

    qsort(lentas, stats->cantidad_urls,
          sizeof(StatEntry), comparar_latencia_promedio);

    size_t cantidad_lentas = stats->cantidad_urls;

    if (cantidad_lentas > TOP_MOSTRAR) {
        cantidad_lentas = TOP_MOSTRAR;
    }

    for (size_t i = 0; i < cantidad_lentas; i++) {

        double promedio = 0.0;

        if (lentas[i].cantidad > 0) {

            promedio = lentas[i].latencia_total
                     / lentas[i].cantidad;
        }

        mvprintw(24 + (int)i, 2,
                 "%2zu. %-40.40s %.4f s",
                 i + 1,
                 lentas[i].nombre,
                 promedio);
    }

    mvprintw(LINES - 2, 2,
             "Actualizacion cada segundo | LogPulse");

    refresh();
}

/*
 * Programa principal.
 */
int main(int argc, char *argv[]) {

    if (argc != 2) {

        printf("Uso: %s archivo.log\n", argv[0]);

        return EXIT_FAILURE;
    }

    const char *ruta = argv[1];

    Stats stats;

    if (cargar_estadisticas(ruta, &stats) == -1) {

        perror("Error leyendo archivo");

        return EXIT_FAILURE;
    }

    /*
     * Inicializamos ncurses.
     */
    initscr();

    cbreak();

    noecho();

    curs_set(0);

    timeout(1000);

    /*
     * Colores.
     */
    if (has_colors()) {

        start_color();

        use_default_colors();

        init_pair(1, COLOR_GREEN, -1);
        init_pair(2, COLOR_RED, -1);
        init_pair(3, COLOR_CYAN, -1);
        init_pair(4, COLOR_YELLOW, -1);
    }

    int pausado = 0;

    unsigned long solicitudes_anterior =
        stats.total_requests;

    double solicitudes_segundo = 0.0;

    int tecla;

    while (1) {

        /*
         * Actualizamos estadisticas si no esta pausado.
         */
        if (!pausado) {

            if (cargar_estadisticas(ruta, &stats) == 0) {

                solicitudes_segundo =
                    (double)(stats.total_requests
                    - solicitudes_anterior);

                solicitudes_anterior =
                    stats.total_requests;
            }
        }

        dibujar_dashboard(
            &stats,
            solicitudes_segundo,
            ruta,
            pausado
        );

        tecla = getch();

        if (tecla == 'q' || tecla == 'Q') {

            break;
        }

        if (tecla == 'p' || tecla == 'P') {

            pausado = !pausado;
        }

        if (tecla == 'e' || tecla == 'E') {

            if (exportar_csv(&stats) == 0) {

                mvprintw(LINES - 3, 2,
                         "CSV exportado: results/dashboard_export.csv");

            } else {

                mvprintw(LINES - 3, 2,
                         "Error exportando CSV");
            }

            refresh();

            sleep(1);
        }
    }

    /*
     * Restauramos la terminal.
     */
    endwin();

    printf("Dashboard finalizado.\n");

    return EXIT_SUCCESS;
}