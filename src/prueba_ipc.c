#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include "ipc.h"

int main(void) {

    printf("=== DEMOSTRACION IPC LOGPULSE ===\n\n");

    /* Crear objeto de memoria compartida */

    shm_unlink(SHM_NAME);

    int fd = shm_open(
        SHM_NAME,
        O_CREAT | O_RDWR,
        0666
    );

    if (fd == -1) {
        perror("Error en shm_open");
        return EXIT_FAILURE;
    }

    /* Establecer el tamaño */

    if (ftruncate(fd, sizeof(SharedDataIPC)) == -1) {
        perror("Error en ftruncate");
        shm_unlink(SHM_NAME);
        close(fd);
        return EXIT_FAILURE;
    }

    /* Mapear la memoria compartida */

    SharedDataIPC *data = mmap(
        NULL,
        sizeof(SharedDataIPC),
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        fd,
        0
    );

    if (data == MAP_FAILED) {
        perror("Error en mmap");
        shm_unlink(SHM_NAME);
        close(fd);
        return EXIT_FAILURE;
    }

    close(fd);

    /* Inicializar datos */

    data->resultado = 0;
    data->proceso_hijo_terminado = 0;

    snprintf(
        data->mensaje,
        sizeof(data->mensaje),
        "Esperando al proceso hijo"
    );

    printf("Padre: memoria compartida creada.\n");
    printf("Padre PID: %d\n", getpid());

    /* Crear proceso hijo */

    pid_t pid = fork();

    if (pid == -1) {

        perror("Error en fork");

        munmap(data, sizeof(SharedDataIPC));
        shm_unlink(SHM_NAME);

        return EXIT_FAILURE;
    }

    if (pid == 0) {

        /* Código del hijo */

        printf("\nHijo: iniciado.\n");
        printf("Hijo PID: %d\n", getpid());

        int suma = 0;

        for (int i = 1; i <= 100; i++) {
            suma += i;
        }

        data->resultado = suma;

        snprintf(
            data->mensaje,
            sizeof(data->mensaje),
            "El hijo calculo la suma de 1 a 100"
        );

        data->proceso_hijo_terminado = 1;

        printf("Hijo: cálculo terminado.\n");

        munmap(data, sizeof(SharedDataIPC));

        exit(EXIT_SUCCESS);
    }

    /* Código del padre */

    printf("\nPadre: esperando al hijo PID %d...\n", pid);

    int estado;

    if (waitpid(pid, &estado, 0) == -1) {

        perror("Error en waitpid");

        munmap(data, sizeof(SharedDataIPC));
        shm_unlink(SHM_NAME);

        return EXIT_FAILURE;
    }

    printf("\nPadre: hijo finalizado.\n");

    if (WIFEXITED(estado) && WEXITSTATUS(estado) == 0) {

        printf("\n=== DATOS RECIBIDOS ===\n");

        printf("Resultado: %d\n", data->resultado);
        printf("Mensaje: %s\n", data->mensaje);

        printf(
            "Hijo termino correctamente: %s\n",
            data->proceso_hijo_terminado ? "SI" : "NO"
        );

    } else {

        printf("El hijo finalizó con error.\n");
    }

    /* Liberar recursos */

    munmap(data, sizeof(SharedDataIPC));

    shm_unlink(SHM_NAME);

    printf("\nMemoria compartida liberada.\n");

    return EXIT_SUCCESS;
}
