#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <limits.h>
#include <errno.h>

#define BUFFER_EVENTOS 8192

typedef struct {
    char directorio[PATH_MAX];
    char nombre_archivo[PATH_MAX];
    char ruta_completa[PATH_MAX];
} RutaLog;

/*
 * Separa una ruta en directorio y nombre del archivo.
 */
int separar_ruta(const char *ruta, RutaLog *r) {

    if (strlen(ruta) >= sizeof(r->ruta_completa)) {
        fprintf(stderr, "Ruta demasiado larga.\n");
        return -1;
    }

    strcpy(r->ruta_completa, ruta);

    char *ultima_barra = strrchr(r->ruta_completa, '/');

    if (ultima_barra == NULL) {

        strcpy(r->directorio, ".");
        strcpy(r->nombre_archivo, ruta);

    } else {

        *ultima_barra = '\0';

        strcpy(r->nombre_archivo, ultima_barra + 1);

        if (r->ruta_completa[0] == '\0') {
            strcpy(r->directorio, "/");
        } else {
            strcpy(r->directorio, r->ruta_completa);
        }

        /*
         * Reconstruimos la ruta original.
         */
        if (strcmp(r->directorio, "/") == 0) {

            snprintf(r->ruta_completa,
                     sizeof(r->ruta_completa),
                     "/%s",
                     r->nombre_archivo);

        } else {

            snprintf(r->ruta_completa,
                     sizeof(r->ruta_completa),
                     "%s/%s",
                     r->directorio,
                     r->nombre_archivo);
        }
    }

    return 0;
}

/*
 * Lee los registros pendientes desde la posicion actual.
 */
void leer_nuevas_lineas(FILE *archivo) {

    if (archivo == NULL) {
        return;
    }

    char *linea = NULL;
    size_t capacidad = 0;

    ssize_t longitud;

    while ((longitud = getline(&linea, &capacidad, archivo)) != -1) {

        if (longitud > 0 && linea[longitud - 1] == '\n') {
            linea[longitud - 1] = '\0';
        }

        printf("[LOG] %s\n", linea);
    }

    free(linea);
}

/*
 * Cambia al archivo actual de la ruta monitoreada.
 *
 * Si el archivo fue reemplazado, cerramos el anterior
 * y abrimos el nuevo.
 */
int cambiar_archivo(
    int fd_inotify,
    int *watch_archivo,
    FILE **archivo,
    const RutaLog *ruta
) {

    struct stat estado_nuevo;

    if (stat(ruta->ruta_completa, &estado_nuevo) == -1) {

        if (errno == ENOENT) {

            printf("[ROTACION] El archivo activo no existe actualmente.\n");

            if (*archivo != NULL) {
                leer_nuevas_lineas(*archivo);
                fclose(*archivo);
                *archivo = NULL;
            }

            if (*watch_archivo != -1) {
                inotify_rm_watch(fd_inotify, *watch_archivo);
                *watch_archivo = -1;
            }

            return 0;
        }

        perror("Error en stat");

        return -1;
    }

    /*
     * Comprobamos si el archivo es el mismo inode.
     */
    if (*archivo != NULL) {

        struct stat estado_actual;

        if (fstat(fileno(*archivo), &estado_actual) == 0) {

            if (estado_actual.st_dev == estado_nuevo.st_dev &&
                estado_actual.st_ino == estado_nuevo.st_ino) {

                return 0;
            }
        }
    }

    printf("[ROTACION] Detectado un nuevo archivo activo.\n");

    /*
     * Leemos lo pendiente del archivo antiguo.
     */
    if (*archivo != NULL) {

        leer_nuevas_lineas(*archivo);

        fclose(*archivo);

        *archivo = NULL;
    }

    /*
     * Quitamos la vigilancia del archivo anterior.
     */
    if (*watch_archivo != -1) {

        inotify_rm_watch(fd_inotify, *watch_archivo);

        *watch_archivo = -1;
    }

    /*
     * Abrimos el nuevo archivo.
     */
    *archivo = fopen(ruta->ruta_completa, "r");

    if (*archivo == NULL) {

        perror("Error abriendo nuevo archivo");

        return -1;
    }

    /*
     * Registramos vigilancia sobre el nuevo archivo.
     */
    *watch_archivo = inotify_add_watch(
        fd_inotify,
        ruta->ruta_completa,
        IN_MODIFY | IN_MOVE_SELF | IN_DELETE_SELF
    );

    if (*watch_archivo == -1) {

        perror("Error registrando nuevo watch");

        fclose(*archivo);

        *archivo = NULL;

        return -1;
    }

    /*
     * Leemos el contenido del nuevo archivo.
     */
    leer_nuevas_lineas(*archivo);

    return 0;
}

int main(int argc, char *argv[]) {

    if (argc != 2) {

        printf("Uso: %s archivo.log\n", argv[0]);

        return EXIT_FAILURE;
    }

    RutaLog ruta;

    if (separar_ruta(argv[1], &ruta) == -1) {
        return EXIT_FAILURE;
    }

    printf("====================================\n");
    printf(" LOGPULSE - MONITOR CON ROTACION\n");
    printf("====================================\n");

    printf("Directorio: %s\n", ruta.directorio);
    printf("Archivo: %s\n", ruta.nombre_archivo);

    /*
     * Abrimos el archivo activo.
     */
    FILE *archivo = fopen(ruta.ruta_completa, "r");

    if (archivo == NULL) {

        perror("Error abriendo archivo");

        return EXIT_FAILURE;
    }

    /*
     * Creamos inotify.
     */
    int fd_inotify = inotify_init();

    if (fd_inotify == -1) {

        perror("Error en inotify_init");

        fclose(archivo);

        return EXIT_FAILURE;
    }

    /*
     * Vigilamos el directorio.
     */
    int watch_directorio = inotify_add_watch(
        fd_inotify,
        ruta.directorio,
        IN_CREATE | IN_MOVED_FROM | IN_MOVED_TO | IN_DELETE
    );

    if (watch_directorio == -1) {

        perror("Error vigilando directorio");

        close(fd_inotify);
        fclose(archivo);

        return EXIT_FAILURE;
    }

    /*
     * Vigilamos el archivo activo.
     */
    int watch_archivo = inotify_add_watch(
        fd_inotify,
        ruta.ruta_completa,
        IN_MODIFY | IN_MOVE_SELF | IN_DELETE_SELF
    );

    if (watch_archivo == -1) {

        perror("Error vigilando archivo");

        inotify_rm_watch(fd_inotify, watch_directorio);

        close(fd_inotify);
        fclose(archivo);

        return EXIT_FAILURE;
    }

    printf("\nMonitor iniciado.\n");
    printf("Leyendo logs existentes...\n\n");

    leer_nuevas_lineas(archivo);

    printf("\nEsperando modificaciones y rotaciones...\n");
    printf("Presiona Ctrl+C para terminar.\n\n");

    /*
     * Bucle principal.
     */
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

        size_t posicion = 0;

        while (posicion < (size_t)longitud) {

            struct inotify_event *evento =
                (struct inotify_event *)(buffer + posicion);

            /*
             * Eventos sobre el directorio.
             */
            if (evento->wd == watch_directorio &&
                evento->len > 0) {

                if (strcmp(evento->name,
                           ruta.nombre_archivo) == 0) {

                    if (evento->mask & IN_CREATE) {

                        printf("\n[EVENTO] Nuevo archivo creado: %s\n",
                               evento->name);

                        cambiar_archivo(
                            fd_inotify,
                            &watch_archivo,
                            &archivo,
                            &ruta
                        );
                    }

                    if (evento->mask & IN_MOVED_TO) {

                        printf("\n[EVENTO] Archivo movido hacia la ruta activa: %s\n",
                               evento->name);

                        cambiar_archivo(
                            fd_inotify,
                            &watch_archivo,
                            &archivo,
                            &ruta
                        );
                    }

                    if (evento->mask & IN_MOVED_FROM) {

                        printf("\n[EVENTO] Archivo activo movido: %s\n",
                               evento->name);

                        cambiar_archivo(
                            fd_inotify,
                            &watch_archivo,
                            &archivo,
                            &ruta
                        );
                    }

                    if (evento->mask & IN_DELETE) {

                        printf("\n[EVENTO] Archivo activo eliminado: %s\n",
                               evento->name);

                        cambiar_archivo(
                            fd_inotify,
                            &watch_archivo,
                            &archivo,
                            &ruta
                        );
                    }
                }
            }

            /*
             * Eventos sobre el archivo activo.
             */
            if (evento->wd == watch_archivo) {

                if (evento->mask & IN_MODIFY) {

                    printf("\n[EVENTO] Archivo activo modificado.\n");

                    leer_nuevas_lineas(archivo);
                }

                if (evento->mask & IN_MOVE_SELF) {

                    printf("\n[EVENTO] El archivo activo fue renombrado.\n");

                    cambiar_archivo(
                        fd_inotify,
                        &watch_archivo,
                        &archivo,
                        &ruta
                    );
                }

                if (evento->mask & IN_DELETE_SELF) {

                    printf("\n[EVENTO] El archivo activo fue eliminado.\n");

                    cambiar_archivo(
                        fd_inotify,
                        &watch_archivo,
                        &archivo,
                        &ruta
                    );
                }
            }

            posicion += sizeof(struct inotify_event)
                      + evento->len;
        }
    }

    /*
     * Liberamos recursos.
     */
    if (watch_archivo != -1) {
        inotify_rm_watch(fd_inotify, watch_archivo);
    }

    inotify_rm_watch(fd_inotify, watch_directorio);

    close(fd_inotify);

    if (archivo != NULL) {
        fclose(archivo);
    }

    printf("\nMonitor finalizado.\n");

    return EXIT_SUCCESS;
}