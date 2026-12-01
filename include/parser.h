#ifndef PARSER_H
#define PARSER_H

#define IP_MAX 64
#define FECHA_MAX 64
#define METODO_MAX 16
#define URL_MAX 256
#define PROTOCOLO_MAX 32
#define REFERER_MAX 128
#define AGENTE_MAX 256

typedef struct {
    char ip[IP_MAX];
    char fecha[FECHA_MAX];
    char metodo[METODO_MAX];
    char url[URL_MAX];
    char protocolo[PROTOCOLO_MAX];

    int status;
    long bytes;
    char referer[REFERER_MAX];
    char agente[AGENTE_MAX];

    double latencia;
} LogEntry;

/*
 * Interpreta una línea del log.
 *
 * Retorna:
 * 1 = registro válido
 * 0 = registro mal formado
 */
int parse_log_line(const char *linea, LogEntry *registro);

#endif
