#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdint.h>

#define MAX_LINE 1024

/* Direcciones IP simuladas */
static const char *ips[] = {
    "192.168.1.10",
    "192.168.1.25",
    "10.0.0.15",
    "10.0.0.20",
    "172.16.0.5",
    "172.16.0.30",
    "203.0.113.8",
    "203.0.113.15"
};

/* URLs simuladas */
static const char *urls[] = {
    "/",
    "/inicio",
    "/productos",
    "/login",
    "/api/notas",
    "/api/usuarios",
    "/contacto",
    "/dashboard",
    "/imagenes/logo.png",
    "/api/productos?id=10"
};

/* Métodos HTTP */
static const char *methods[] = {
    "GET",
    "GET",
    "GET",
    "POST",
    "PUT",
    "DELETE"
};

/* Agentes de usuario simulados */
static const char *agents[] = {
    "Mozilla/5.0",
    "Chrome/120.0",
    "Firefox/121.0",
    "Safari/17.0",
    "curl/8.0"
};

/*
 * Genera un código HTTP.
 * La mayoría serán respuestas exitosas.
 */
static int generar_status(void)
{
    int numero = rand() % 100;

    if (numero < 75)
        return 200;

    if (numero < 82)
        return 301;

    if (numero < 90)
        return 404;

    if (numero < 95)
        return 403;

    if (numero < 98)
        return 500;

    return 503;
}

/*
 * Genera un tiempo de respuesta
 * entre 0.001 y 2.000 segundos.
 */
static double generar_latencia(void)
{
    return (double)(rand() % 2000 + 1) / 1000.0;
}

/*
 * Construye una línea de log con formato Apache.
 */
static void generar_linea(char *linea, size_t capacidad)
{
    time_t ahora = time(NULL);
    struct tm tiempo_local;

    localtime_r(&ahora, &tiempo_local);

    char fecha[64];

    strftime(
        fecha,
        sizeof(fecha),
        "%d/%b/%Y:%H:%M:%S %z",
        &tiempo_local
    );

    const char *ip =
        ips[rand() % (sizeof(ips) / sizeof(ips[0]))];

    const char *metodo =
        methods[rand() % (sizeof(methods) / sizeof(methods[0]))];

    const char *url =
        urls[rand() % (sizeof(urls) / sizeof(urls[0]))];

    const char *agente =
        agents[rand() % (sizeof(agents) / sizeof(agents[0]))];

    int status = generar_status();

    int bytes = rand() % 5000 + 100;

    double latencia = generar_latencia();

    snprintf(
        linea,
        capacidad,
        "%s - - [%s] \"%s %s HTTP/1.1\" %d %d \"-\" \"%s\" %.3f\n",
        ip,
        fecha,
        metodo,
        url,
        status,
        bytes,
        agente,
        latencia
    );
}

/*
 * Espera el tiempo necesario para mantener
 * la velocidad de generación solicitada.
 */
static void esperar_intervalo(long nanosegundos)
{
    struct timespec espera;

    espera.tv_sec = nanosegundos / 1000000000L;
    espera.tv_nsec = nanosegundos % 1000000000L;

    while (nanosleep(&espera, &espera) == -1)
    {
        if (errno != EINTR)
        {
            perror("Error en nanosleep");
            break;
        }
    }
}

/*
 * Archiva el log actual y crea uno nuevo.
 * El archivo anterior queda con extensión .1
 */
static FILE *rotar_archivo(
    const char *ruta,
    size_t *tamano_actual
)
{
    char ruta_archivo[MAX_LINE];

    snprintf(
        ruta_archivo,
        sizeof(ruta_archivo),
        "%s.1",
        ruta
    );

    if (rename(ruta, ruta_archivo) == -1)
    {
        perror("Error al rotar archivo");
        return NULL;
    }

    FILE *nuevo = fopen(ruta, "w");

    if (nuevo == NULL)
    {
        perror("Error al crear nuevo log");
        return NULL;
    }

    *tamano_actual = 0;

    printf("Rotacion realizada: %s -> %s\n",
           ruta,
           ruta_archivo);

    return nuevo;
}

int main(int argc, char *argv[])
{
    long registros_por_segundo = 10;
    long cantidad_registros = 0;
    size_t limite_rotacion = 0;

    const char *ruta_salida = "logs/access.log";

    int opcion;

    while ((opcion = getopt(argc, argv, "r:n:o:R:h")) != -1)
    {
        switch (opcion)
        {
            case 'r':
                registros_por_segundo = atol(optarg);
                break;

            case 'n':
                cantidad_registros = atol(optarg);
                break;

            case 'o':
                ruta_salida = optarg;
                break;

            case 'R':
                limite_rotacion = (size_t)atoll(optarg);
                break;

            case 'h':
                printf(
                    "Uso: %s [-r velocidad] [-n cantidad] "
                    "[-o archivo] [-R bytes] [-h]\n",
                    argv[0]
                );

                printf("\nOpciones:\n");
                printf("  -r  Registros por segundo\n");
                printf("  -n  Cantidad de registros (0 = infinito)\n");
                printf("  -o  Archivo de salida\n");
                printf("  -R  Rotar al alcanzar el tamaño indicado\n");
                printf("  -h  Mostrar ayuda\n");

                return EXIT_SUCCESS;

            default:
                fprintf(stderr, "Argumentos incorrectos.\n");
                return EXIT_FAILURE;
        }
    }

    if (registros_por_segundo < 0 ||
        cantidad_registros < 0)
    {
        fprintf(stderr, "Los valores no pueden ser negativos.\n");
        return EXIT_FAILURE;
    }

    /* Inicializar generador aleatorio */
    srand((unsigned int)time(NULL));

    /* Abrir archivo en modo append */
    FILE *archivo = fopen(ruta_salida, "a");

    if (archivo == NULL)
    {
        perror("Error al abrir archivo de salida");
        return EXIT_FAILURE;
    }

    /* Consultar tamaño actual del archivo */
    struct stat informacion;

    size_t tamano_actual = 0;

    if (stat(ruta_salida, &informacion) == 0)
    {
        tamano_actual = (size_t)informacion.st_size;
    }

    long intervalo = 0;

    if (registros_por_segundo > 0)
    {
        intervalo = 1000000000L / registros_por_segundo;
    }

    printf("LogGen iniciado\n");
    printf("Archivo: %s\n", ruta_salida);
    printf("Velocidad: %ld registros/segundo\n",
           registros_por_segundo);
    printf("Cantidad: %ld\n",
           cantidad_registros == 0
           ? -1
           : cantidad_registros);

    printf("Rotacion: %zu bytes\n", limite_rotacion);

    long generados = 0;

    while (cantidad_registros == 0 ||
           generados < cantidad_registros)
    {
        char linea[MAX_LINE];

        generar_linea(linea, sizeof(linea));

        size_t longitud = strlen(linea);

        /* Comprobar si debemos rotar */
        if (limite_rotacion > 0 &&
            tamano_actual + longitud > limite_rotacion)
        {
            fclose(archivo);

            archivo = rotar_archivo(
                ruta_salida,
                &tamano_actual
            );

            if (archivo == NULL)
            {
                return EXIT_FAILURE;
            }
        }

        /* Escribir registro */
        if (fputs(linea, archivo) == EOF)
        {
            perror("Error al escribir log");
            fclose(archivo);
            return EXIT_FAILURE;
        }

        fflush(archivo);

        tamano_actual += longitud;

        generados++;

        if (generados % 1000 == 0)
        {
            printf("%ld registros generados\n", generados);
        }

        /* Controlar velocidad */
        if (intervalo > 0)
        {
            esperar_intervalo(intervalo);
        }
    }

    fclose(archivo);

    printf("\nGeneracion terminada.\n");
    printf("Total generado: %ld registros\n", generados);

    return EXIT_SUCCESS;
}
