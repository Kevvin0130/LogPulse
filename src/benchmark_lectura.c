#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <stdint.h>

typedef struct {
    size_t bytes;
    size_t lineas;
    double tiempo;
} ResultadoBenchmark;

/*
 * Calcula el tiempo transcurrido entre dos instantes.
 */
double calcular_tiempo(
    struct timespec inicio,
    struct timespec fin
) {
    double segundos = fin.tv_sec - inicio.tv_sec;

    double nanosegundos =
        fin.tv_nsec - inicio.tv_nsec;

    return segundos + nanosegundos / 1000000000.0;
}

/*
 * Metodo 1: lectura usando read().
 */
ResultadoBenchmark benchmark_read(const char *archivo) {

    ResultadoBenchmark resultado = {0, 0, 0.0};

    int fd = open(archivo, O_RDONLY);

    if (fd == -1) {
        perror("Error abriendo archivo con read");
        return resultado;
    }

    char buffer[65536];

    struct timespec inicio, fin;

    clock_gettime(CLOCK_MONOTONIC, &inicio);

    ssize_t cantidad;

    while ((cantidad = read(fd, buffer, sizeof(buffer))) > 0) {

        resultado.bytes += (size_t)cantidad;

        for (ssize_t i = 0; i < cantidad; i++) {

            if (buffer[i] == '\n') {
                resultado.lineas++;
            }
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &fin);

    resultado.tiempo = calcular_tiempo(inicio, fin);

    if (cantidad == -1) {
        perror("Error durante read");
    }

    close(fd);

    return resultado;
}

/*
 * Metodo 2: lectura usando mmap().
 */
ResultadoBenchmark benchmark_mmap(const char *archivo) {

    ResultadoBenchmark resultado = {0, 0, 0.0};

    int fd = open(archivo, O_RDONLY);

    if (fd == -1) {
        perror("Error abriendo archivo con mmap");
        return resultado;
    }

    struct stat estado;

    if (fstat(fd, &estado) == -1) {
        perror("Error en fstat");
        close(fd);
        return resultado;
    }

    size_t tamanio = (size_t)estado.st_size;

    resultado.bytes = tamanio;

    if (tamanio == 0) {
        close(fd);
        return resultado;
    }

    char *datos = mmap(
        NULL,
        tamanio,
        PROT_READ,
        MAP_PRIVATE,
        fd,
        0
    );

    if (datos == MAP_FAILED) {
        perror("Error en mmap");
        close(fd);
        return resultado;
    }

    struct timespec inicio, fin;

    clock_gettime(CLOCK_MONOTONIC, &inicio);

    for (size_t i = 0; i < tamanio; i++) {

        if (datos[i] == '\n') {
            resultado.lineas++;
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &fin);

    resultado.tiempo = calcular_tiempo(inicio, fin);

    munmap(datos, tamanio);

    close(fd);

    return resultado;
}

/*
 * Presenta los resultados de una prueba.
 */
void mostrar_resultado(
    const char *nombre,
    ResultadoBenchmark resultado
) {
    printf("\nMetodo: %s\n", nombre);

    printf("Bytes leidos: %zu\n", resultado.bytes);

    printf("Lineas encontradas: %zu\n", resultado.lineas);

    printf("Tiempo: %.6f segundos\n", resultado.tiempo);

    if (resultado.tiempo > 0.0) {

        double mb = resultado.bytes / (1024.0 * 1024.0);

        double velocidad = mb / resultado.tiempo;

        printf("Velocidad: %.2f MB/s\n", velocidad);
    }
}

int main(int argc, char *argv[]) {

    if (argc != 2) {

        printf("Uso: %s archivo.log\n", argv[0]);

        return EXIT_FAILURE;
    }

    const char *archivo = argv[1];

    printf("====================================\n");
    printf(" BENCHMARK READ VS MMAP - LOGPULSE\n");
    printf("====================================\n");

    printf("Archivo: %s\n", archivo);

    ResultadoBenchmark resultado_read =
        benchmark_read(archivo);

    ResultadoBenchmark resultado_mmap =
        benchmark_mmap(archivo);

    mostrar_resultado("read()", resultado_read);

    mostrar_resultado("mmap()", resultado_mmap);

    printf("\n====================================\n");
    printf(" COMPARACION\n");
    printf("====================================\n");

    if (resultado_read.bytes != resultado_mmap.bytes ||
        resultado_read.lineas != resultado_mmap.lineas) {

        printf("ERROR: Los resultados no coinciden.\n");

        return EXIT_FAILURE;
    }

    printf("Verificacion: ambos metodos leyeron los mismos datos.\n");

    if (resultado_read.tiempo > 0.0 &&
        resultado_mmap.tiempo > 0.0) {

        if (resultado_read.tiempo > resultado_mmap.tiempo) {

            double diferencia =
                resultado_read.tiempo / resultado_mmap.tiempo;

            printf("mmap() fue %.2f veces mas rapido.\n",
                   diferencia);

        } else {

            double diferencia =
                resultado_mmap.tiempo / resultado_read.tiempo;

            printf("read() fue %.2f veces mas rapido.\n",
                   diferencia);
        }
    }

    printf("\nBenchmark finalizado.\n");

    return EXIT_SUCCESS;
}