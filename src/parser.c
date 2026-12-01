#include "parser.h"

#include <stdio.h>
#include <string.h>

int parse_log_line(const char *linea, LogEntry *registro) {

    if (linea == NULL || registro == NULL) {
        return 0;
    }

    int campos = sscanf(
        linea,
        "%63s - - [%63[^]]] \"%15s %255s %31[^\"]\" %d %ld \"%127[^\"]\" \"%255[^\"]\" %lf",
        registro->ip,
        registro->fecha,
        registro->metodo,
        registro->url,
        registro->protocolo,
        &registro->status,
        &registro->bytes,
        registro->referer,
        registro->agente,
        &registro->latencia
    );

    if (campos != 10) {
        return 0;
    }

    if (registro->status < 100 || registro->status > 599) {
        return 0;
    }

    if (registro->bytes < 0 || registro->latencia < 0) {
        return 0;
    }

    return 1;
}
