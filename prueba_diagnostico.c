#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

int main(void) {
    FILE *archivo = fopen("logs/stats_test.log", "r");

    if (archivo == NULL) {
        perror("No se pudo abrir el log");
        return 1;
    }

    char *linea = NULL;
    size_t capacidad = 0;
    int numero = 0;
    int validos = 0;
    int invalidos = 0;
    LogEntry registro;

    while (getline(&linea, &capacidad, archivo) != -1) {
        numero++;

        if (parse_log_line(linea, &registro)) {
            validos++;

            if (validos <= 3) {
                printf("VALIDO: IP=%s URL=%s Bytes=%ld\n",
                       registro.ip, registro.url, registro.bytes);
            }
        } else {
            invalidos++;

            if (invalidos <= 3) {
                printf("INVALIDO en linea %d: %s", numero, linea);
            }
        }
    }

    printf("\nTotal: %d\nValidos: %d\nInvalidos: %d\n",
           numero, validos, invalidos);

    free(linea);
    fclose(archivo);
    return 0;
}
