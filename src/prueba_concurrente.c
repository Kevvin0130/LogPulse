#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

#include "parser.h"
#include "stats.h"
#include "queue.h"

#define NUM_CONSUMIDORES 3

typedef struct {

    Queue queue;

    Stats stats;

    pthread_mutex_t stats_mutex;

    const char *ruta_archivo;

} SharedData;

/*
 * Hilo productor:
 * lee el archivo, interpreta los registros
 * y los coloca en el buffer.
 */
void *productor(void *arg) {

    SharedData *data = arg;

    FILE *archivo = fopen(data->ruta_archivo, "r");

    if (archivo == NULL) {
        perror("Productor: error al abrir archivo");
        queue_finish(&data->queue);
        return NULL;
    }

    char *linea = NULL;
    size_t capacidad = 0;

    LogEntry registro;

    while (getline(&linea, &capacidad, archivo) != -1) {

        if (parse_log_line(linea, &registro)) {

            if (queue_push(&data->queue, &registro) <= 0) {
                break;
            }

        } else {

            pthread_mutex_lock(&data->stats_mutex);

            data->stats.registros_invalidos++;

            pthread_mutex_unlock(&data->stats_mutex);
        }
    }

    free(linea);
    fclose(archivo);

    queue_finish(&data->queue);

    printf("Productor: terminó de leer el archivo.\n");

    return NULL;
}

/*
 * Hilo consumidor:
 * retira registros del buffer y actualiza estadísticas.
 */
void *consumidor(void *arg) {

    SharedData *data = arg;

    LogEntry registro;

    unsigned long procesados = 0;

    while (queue_pop(&data->queue, &registro) == 1) {

        pthread_mutex_lock(&data->stats_mutex);

        stats_update(&data->stats, &registro);

        pthread_mutex_unlock(&data->stats_mutex);

        procesados++;
    }

    printf(
        "Consumidor %lu: procesó %lu registros.\n",
        (unsigned long)pthread_self(),
        procesados
    );

    return NULL;
}

int main(int argc, char *argv[]) {

    const char *ruta = "logs/access.log";

    if (argc >= 2) {
        ruta = argv[1];
    }

    SharedData data;

    memset(&data, 0, sizeof(data));

    data.ruta_archivo = ruta;

    stats_init(&data.stats);

    if (queue_init(&data.queue) != 0) {
        fprintf(stderr, "Error al inicializar buffer.\n");
        return EXIT_FAILURE;
    }

    if (pthread_mutex_init(&data.stats_mutex, NULL) != 0) {
        fprintf(stderr, "Error al inicializar mutex estadísticas.\n");
        queue_destroy(&data.queue);
        return EXIT_FAILURE;
    }

    pthread_t hilo_productor;
    pthread_t hilos_consumidores[NUM_CONSUMIDORES];

    struct timespec inicio, fin;

    clock_gettime(CLOCK_MONOTONIC, &inicio);

    printf("====================================\n");
    printf(" LOGPULSE - PROCESAMIENTO CONCURRENTE\n");
    printf("====================================\n");

    printf("Archivo: %s\n", ruta);
    printf("Consumidores: %d\n", NUM_CONSUMIDORES);
    printf("Buffer: %d registros\n\n", BUFFER_SIZE);

    /* Crear consumidores */

    for (int i = 0; i < NUM_CONSUMIDORES; i++) {

        if (pthread_create(
                &hilos_consumidores[i],
                NULL,
                consumidor,
                &data
            ) != 0) {

            fprintf(stderr, "Error creando consumidor.\n");

            queue_finish(&data.queue);

            for (int j = 0; j < i; j++) {
                pthread_join(hilos_consumidores[j], NULL);
            }

            queue_destroy(&data.queue);
            pthread_mutex_destroy(&data.stats_mutex);

            return EXIT_FAILURE;
        }
    }

    /* Crear productor */

    if (pthread_create(
            &hilo_productor,
            NULL,
            productor,
            &data
        ) != 0) {

        fprintf(stderr, "Error creando productor.\n");

        queue_finish(&data.queue);

        for (int i = 0; i < NUM_CONSUMIDORES; i++) {
            pthread_join(hilos_consumidores[i], NULL);
        }

        queue_destroy(&data.queue);
        pthread_mutex_destroy(&data.stats_mutex);

        return EXIT_FAILURE;
    }

    /* Esperar al productor */

    pthread_join(hilo_productor, NULL);

    /* Esperar a los consumidores */

    for (int i = 0; i < NUM_CONSUMIDORES; i++) {
        pthread_join(hilos_consumidores[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &fin);

    double tiempo =
        (fin.tv_sec - inicio.tv_sec) +
        (fin.tv_nsec - inicio.tv_nsec) / 1000000000.0;

    printf("\nTodos los hilos finalizaron.\n");

    stats_print(&data.stats);

    printf("\nRENDIMIENTO CONCURRENTE\n");

    printf("Tiempo total: %.6f segundos\n", tiempo);

    if (tiempo > 0.0) {

        printf(
            "Registros por segundo: %.2f\n",
            data.stats.total_requests / tiempo
        );
    }

    queue_destroy(&data.queue);

    pthread_mutex_destroy(&data.stats_mutex);

    return EXIT_SUCCESS;
}
