#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/inotify.h>
#include <errno.h>

#define BUFFER_EVENTOS 4096

/*
 * Lee todas las lineas nuevas disponibles
 * desde la posicion actual del archivo.
 */
void leer_nuevas_lineas(FILE *archivo) {

    char *linea = NULL;
    size_t capacidad = 0;

    ssize_t longitud;

    while ((longitud = getline(&linea, &capacidad, archivo)) != -1) {

        /*
         * Eliminamos el salto de linea
         * para mostrar el registro limpio.
         */
        if (longitud > 0 && linea[longitud - 1] == '\n') {
            linea[longitud - 1] = '\0';
        }

        printf("[NUEVO LOG] %s\n", linea);
    }

    free(linea);
}

int main(int argc, char *argv[]) {

    if (argc != 2) {

        printf("Uso: %s archivo.log\n", argv[0]);

        return EXIT_FAILURE;
    }

    const char *ruta = argv[1];

    printf("====================================\n");
    printf(" LOGPULSE - MONITOR EN VIVO\n");
    printf("====================================\n");

    printf("Archivo monitoreado: %s\n", ruta);

    /*
     * Abrimos el archivo en modo lectura.
     */
    FILE *archivo = fopen(ruta, "r");

    if (archivo == NULL) {

        perror("Error abriendo archivo");

        return EXIT_FAILURE;
    }

    /*
     * Creamos el descriptor de inotify.
     */
    int fd_inotify = inotify_init();

    if (fd_inotify == -1) {

        perror("Error en inotify_init");

        fclose(archivo);

        return EXIT_FAILURE;
    }

    /*
     * Registramos los eventos que queremos detectar.
     */
    int watch = inotify_add_watch(
        fd_inotify,
        ruta,
        IN_MODIFY | IN_MOVE_SELF | IN_DELETE_SELF
    );

    if (watch == -1) {

        perror("Error en inotify_add_watch");

        close(fd_inotify);
        fclose(archivo);

        return EXIT_FAILURE;
    }

    printf("\nMonitor iniciado correctamente.\n");
    printf("Leyendo contenido existente...\n\n");

    /*
     * Procesamos primero los registros que ya existen.
     */
    leer_nuevas_lineas(archivo);

    printf("\nEsperando nuevos registros...\n");
    printf("Genera logs desde otra terminal.\n\n");

    /*
     * Bucle de monitoreo.
     */
     int terminar = 0;
    while (1) {

        char buffer[BUFFER_EVENTOS]
            __attribute__((aligned(__alignof__(struct inotify_event))));

        ssize_t longitud = read(
            fd_inotify,
            buffer,
            sizeof(buffer)
        );

        if (longitud == -1) {

            if (errno == EINTR) {
                continue;
            }

            perror("Error leyendo eventos");

            break;
        }

        if (longitud == 0) {
            continue;
        }

        /*
         * Recorremos todos los eventos recibidos.
         */
        size_t posicion = 0;

        while (posicion < (size_t)longitud) {

            struct inotify_event *evento =
                (struct inotify_event *)(buffer + posicion);

            if (evento->mask & IN_MODIFY) {

                printf("\n[EVENTO] Archivo modificado.\n");

                /*
                 * Leemos solamente los datos nuevos.
                 * getline continua desde la posicion
                 * anterior del archivo.
                 */
                leer_nuevas_lineas(archivo);
            }

            if (evento->mask & IN_MOVE_SELF) {

                printf("\n[EVENTO] El archivo fue movido o renombrado.\n");
                printf("La rotacion sera gestionada en una fase posterior.\n");

                terminar = 1;
            }

            if (evento->mask & IN_DELETE_SELF) {

                printf("\n[EVENTO] El archivo fue eliminado.\n");

                terminar = 1;
            }

            posicion += sizeof(struct inotify_event)
                      + evento->len;
        }
        if (terminar){
            break;
        }
    }

    /*
     * Liberamos recursos.
     */
    inotify_rm_watch(fd_inotify, watch);

    close(fd_inotify);

    fclose(archivo);

    printf("\nMonitor finalizado.\n");

    return EXIT_SUCCESS;
}