#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>

/*
 * Estas variables pueden modificarse de forma segura
 * desde un manejador de señales.
 */
volatile sig_atomic_t solicitar_salida = 0;
volatile sig_atomic_t hijo_termino = 0;

/*
 * Manejador para SIGINT y SIGTERM.
 * Solo modifica una bandera.
 */
void manejar_salida(int senal) {
    (void)senal;
    solicitar_salida = 1;
}

/*
 * Manejador para SIGCHLD.
 * Indica que un proceso hijo terminó.
 */
void manejar_hijo(int senal) {
    (void)senal;
    hijo_termino = 1;
}

int main(void) {

    struct sigaction accion_salida;
    struct sigaction accion_hijo;

    /* Configurar SIGINT y SIGTERM */
    accion_salida.sa_handler = manejar_salida;
    sigemptyset(&accion_salida.sa_mask);
    accion_salida.sa_flags = 0;

    if (sigaction(SIGINT, &accion_salida, NULL) == -1 ||
        sigaction(SIGTERM, &accion_salida, NULL) == -1) {
        perror("Error configurando SIGINT/SIGTERM");
        return EXIT_FAILURE;
    }

    /* Configurar SIGCHLD */
    accion_hijo.sa_handler = manejar_hijo;
    sigemptyset(&accion_hijo.sa_mask);
    accion_hijo.sa_flags = 0;

    if (sigaction(SIGCHLD, &accion_hijo, NULL) == -1) {
        perror("Error configurando SIGCHLD");
        return EXIT_FAILURE;
    }

    printf("====================================\n");
    printf(" LOGPULSE - PRUEBA DE SEÑALES\n");
    printf("====================================\n");
    printf("PID del proceso principal: %d\n", getpid());

    /* Crear un proceso hijo */
    pid_t hijo = fork();

    if (hijo == -1) {
        perror("Error al crear proceso hijo");
        return EXIT_FAILURE;
    }

    if (hijo == 0) {

        printf("[HIJO] Proceso iniciado. PID: %d\n", getpid());
        printf("[HIJO] Trabajare durante 5 segundos.\n");

        sleep(5);

        printf("[HIJO] Trabajo terminado.\n");

        _exit(EXIT_SUCCESS);
    }

    printf("[PADRE] Proceso hijo creado. PID: %d\n", hijo);
    printf("[PADRE] Esperando señales...\n");
    printf("[PADRE] Presiona Ctrl+C para terminar.\n\n");

    int hijo_recolectado = 0;

    while (!solicitar_salida) {

        /*
         * Si recibimos SIGCHLD, revisamos el estado
         * del proceso hijo desde el flujo principal.
         */
        if (hijo_termino) {

            hijo_termino = 0;

            int estado;
            pid_t resultado;

            do {
                resultado = waitpid(hijo, &estado, WNOHANG);
            } while (resultado == -1 && errno == EINTR);

            if (resultado == hijo) {

                hijo_recolectado = 1;

                if (WIFEXITED(estado)) {
                    printf("[PADRE] El hijo termino con codigo: %d\n",
                           WEXITSTATUS(estado));
                } else if (WIFSIGNALED(estado)) {
                    printf("[PADRE] El hijo termino por señal: %d\n",
                           WTERMSIG(estado));
                }
            }
        }

        sleep(1);
    }

    printf("\n[PADRE] Señal de cierre recibida.\n");

    /*
     * Si el hijo todavía no terminó, esperamos su finalización.
     */
    if (!hijo_recolectado) {

        int estado;
        pid_t resultado;

        do {
            resultado = waitpid(hijo, &estado, 0);
        } while (resultado == -1 && errno == EINTR);

        if (resultado == hijo) {
            printf("[PADRE] Proceso hijo recolectado correctamente.\n");
        }
    }

    printf("[PADRE] Cerrando recursos.\n");
    printf("[PADRE] Finalizacion ordenada de LogPulse.\n");

    return EXIT_SUCCESS;
}
