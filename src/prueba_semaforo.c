#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <errno.h>

#define SHM_NAME "/logpulse_sem_shm"

typedef struct {
    sem_t semaforo;
    int resultado;
    char mensaje[128];
} DatosCompartidos;

int main(void) {
    printf("=== DEMOSTRACION DE SEMAFOROS ===\n\n");

    shm_unlink(SHM_NAME);

    int fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);

    if (fd == -1) {
        perror("Error en shm_open");
        return EXIT_FAILURE;
    }

    if (ftruncate(fd, sizeof(DatosCompartidos)) == -1) {
        perror("Error en ftruncate");
        close(fd);
        shm_unlink(SHM_NAME);
        return EXIT_FAILURE;
    }

    DatosCompartidos *datos = mmap(
        NULL,
        sizeof(DatosCompartidos),
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        fd,
        0
    );

    if (datos == MAP_FAILED) {
        perror("Error en mmap");
        close(fd);
        shm_unlink(SHM_NAME);
        return EXIT_FAILURE;
    }

    close(fd);

    datos->resultado = 0;

    snprintf(datos->mensaje, sizeof(datos->mensaje),
             "Esperando sincronizacion");

    /*
     * pshared = 1:
     * el semaforo se comparte entre procesos.
     *
     * valor inicial = 0:
     * el padre comenzara bloqueado.
     */
    if (sem_init(&datos->semaforo, 1, 0) == -1) {
        perror("Error en sem_init");
        munmap(datos, sizeof(DatosCompartidos));
        shm_unlink(SHM_NAME);
        return EXIT_FAILURE;
    }

    printf("Padre: semaforo creado con valor inicial 0.\n");
    printf("Padre PID: %d\n", getpid());

    pid_t pid = fork();

    if (pid == -1) {
        perror("Error en fork");
        sem_destroy(&datos->semaforo);
        munmap(datos, sizeof(DatosCompartidos));
        shm_unlink(SHM_NAME);
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        printf("\nHijo: realizando calculo...\n");

        int suma = 0;

        for (int i = 1; i <= 100; i++) {
            suma += i;
        }

        datos->resultado = suma;

        snprintf(datos->mensaje, sizeof(datos->mensaje),
                 "El hijo termino el calculo correctamente");

        printf("Hijo: resultado calculado = %d\n", suma);

        /*
         * Avisa al padre que ya puede continuar.
         */
        if (sem_post(&datos->semaforo) == -1) {
            perror("Error en sem_post");
            _exit(EXIT_FAILURE);
        }

        printf("Hijo: semaforo liberado.\n");

        _exit(EXIT_SUCCESS);
    }

    printf("\nPadre: esperando la senal del hijo...\n");

    /*
     * El padre queda bloqueado hasta que
     * el hijo ejecute sem_post().
     */
    while (sem_wait(&datos->semaforo) == -1) {
        if (errno != EINTR) {
            perror("Error en sem_wait");
            break;
        }
    }

    printf("\nPadre: senal recibida.\n");

    printf("Resultado recibido: %d\n", datos->resultado);
    printf("Mensaje: %s\n", datos->mensaje);

    int estado;

    if (waitpid(pid, &estado, 0) == -1) {
        perror("Error en waitpid");
    }

    printf("\nPadre: hijo finalizado.\n");

    sem_destroy(&datos->semaforo);
    munmap(datos, sizeof(DatosCompartidos));
    shm_unlink(SHM_NAME);

    printf("Semaforo y memoria compartida liberados.\n");

    return EXIT_SUCCESS;
}