#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main(void) {
    printf("=== DEMOSTRACION DE PIPE ===\n\n");

    int tuberia[2];

    /*
     * Crear la tuberia.
     * tuberia[0] = lectura
     * tuberia[1] = escritura
     */
    if (pipe(tuberia) == -1) {
        perror("Error al crear pipe");
        return EXIT_FAILURE;
    }

    printf("Padre: pipe creado correctamente.\n");
    printf("Padre PID: %d\n", getpid());

    pid_t pid = fork();

    if (pid == -1) {
        perror("Error en fork");
        close(tuberia[0]);
        close(tuberia[1]);
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        /* PROCESO HIJO */

        close(tuberia[1]);

        printf("\nHijo: esperando mensaje del padre...\n");

        char mensaje[256];

        ssize_t bytes_leidos = read(
            tuberia[0],
            mensaje,
            sizeof(mensaje) - 1
        );

        if (bytes_leidos == -1) {
            perror("Error al leer pipe");
            close(tuberia[0]);
            _exit(EXIT_FAILURE);
        }

        mensaje[bytes_leidos] = '\0';

        printf("Hijo: mensaje recibido:\n");
        printf(">>> %s\n", mensaje);

        close(tuberia[0]);

        _exit(EXIT_SUCCESS);
    }

    /* PROCESO PADRE */

    close(tuberia[0]);

    const char *mensaje =
        "LogPulse: iniciar procesamiento de logs";

    printf("\nPadre: enviando mensaje al hijo...\n");

    ssize_t bytes_escritos = write(
        tuberia[1],
        mensaje,
        strlen(mensaje)
    );

    if (bytes_escritos == -1) {
        perror("Error al escribir en pipe");
        close(tuberia[1]);
        waitpid(pid, NULL, 0);
        return EXIT_FAILURE;
    }

    printf("Padre: mensaje enviado (%zd bytes).\n",
           bytes_escritos);

    close(tuberia[1]);

    int estado;

    if (waitpid(pid, &estado, 0) == -1) {
        perror("Error en waitpid");
        return EXIT_FAILURE;
    }

    printf("\nPadre: hijo finalizado.\n");

    if (WIFEXITED(estado) &&
        WEXITSTATUS(estado) == 0) {

        printf("Comunicacion mediante pipe exitosa.\n");

    } else {
        printf("El hijo termino con error.\n");
    }

    return EXIT_SUCCESS;
}