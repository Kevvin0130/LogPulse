#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "parser.h"
#include "stats.h"

int main(int argc, char *argv[]) {

    const char *ruta = "logs/access.log";

    if (argc >= 2) {
        ruta = argv[1];
    }

    FILE *archivo = fopen(ruta, "r");

    if (archivo == NULL) {
        perror("Error al abrir el archivo");
        return EXIT_FAILURE;
    }

    Stats estadisticas;
    stats_init(&estadisticas);

    LogEntry registro;

    char *linea = NULL;
    size_t capacidad = 0;
    ssize_t longitud;

    unsigned long procesados = 0;

    struct timespec inicio, fin;

    clock_gettime(CLOCK_MONOTONIC, &inicio);

    printf("LogPulse: Analizando archivo\n");
    printf("Archivo: %s\n\n", ruta);

    while ((longitud = getline(&linea, &capacidad, archivo)) != -1) {

        (void)longitud;

        if (parse_log_line(linea, &registro)) {

            stats_update(&estadisticas, &registro);
            procesados++;

        } else {

            estadisticas.registros_invalidos++;
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &fin);

    fclose(archivo);
    free(linea);

    double tiempo =
        (fin.tv_sec - inicio.tv_sec) +
        (fin.tv_nsec - inicio.tv_nsec) / 1000000000.0;

    stats_print(&estadisticas);

    printf("\nRENDIMIENTO DEL ANALISIS\n");

    printf("Registros validos procesados: %lu\n", procesados);

    printf("Tiempo de procesamiento: %.6f segundos\n", tiempo);

    if (tiempo > 0.0) {
        printf(
            "Velocidad de analisis: %.2f registros/segundo\n",
            procesados / tiempo
        );
    }

    return EXIT_SUCCESS;
}
