#include <stdio.h>
#include "parser.h"

int main(void) {

    LogEntry registro;

    const char *linea_valida =
        "192.168.1.10 - - [30/Nov/2026:19:30:15 -0500] "
        "\"GET /productos HTTP/1.1\" 200 1540 "
        "\"-\" \"Chrome/120.0\" 0.245";

    const char *linea_invalida =
        "Esto no es un registro valido";

    printf("=== PRUEBA DEL PARSER ===\n\n");

    if (parse_log_line(linea_valida, &registro)) {

        printf("Registro valido\n");
        printf("IP: %s\n", registro.ip);
        printf("Fecha: %s\n", registro.fecha);
        printf("Metodo: %s\n", registro.metodo);
        printf("URL: %s\n", registro.url);
        printf("Protocolo: %s\n", registro.protocolo);
        printf("Status: %d\n", registro.status);
        printf("Bytes: %ld\n", registro.bytes);
        printf("Referer: %s\n", registro.referer);
        printf("Agente: %s\n", registro.agente);
        printf("Latencia: %.3f segundos\n", registro.latencia);

    } else {

        printf("Error: registro valido no pudo interpretarse\n");
    }

    printf("\n=== PRUEBA DE LINEA INVALIDA ===\n");

    if (parse_log_line(linea_invalida, &registro)) {
        printf("La linea fue aceptada incorrectamente\n");
    } else {
        printf("Linea invalida detectada correctamente\n");
    }

    return 0;
}
