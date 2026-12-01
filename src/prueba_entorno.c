#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

void *saludo_hilo(void *arg)
{
    (void)arg;

    printf("Hola desde un hilo. PID: %d\n", getpid());

    return NULL;
}

int main(void)
{
    pthread_t hilo;

    printf("LogPulse - Prueba del entorno\n");
    printf("Proceso principal. PID: %d\n", getpid());

    if (pthread_create(&hilo, NULL, saludo_hilo, NULL) != 0)
    {
        perror("Error al crear el hilo");
        return EXIT_FAILURE;
    }

    if (pthread_join(hilo, NULL) != 0)
    {
        perror("Error al esperar el hilo");
        return EXIT_FAILURE;
    }

    printf("El hilo termino correctamente.\n");

    return EXIT_SUCCESS;
}
