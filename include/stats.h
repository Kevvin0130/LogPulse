#ifndef STATS_H
#define STATS_H

#include "parser.h"

#define MAX_STATS_ENTRIES 1000
#define TOP_N 10

typedef struct {
    char nombre[URL_MAX];
    unsigned long cantidad;
    double latencia_total;
} StatEntry;

typedef struct {
    unsigned long total_requests;

    unsigned long status_2xx;
    unsigned long status_3xx;
    unsigned long status_4xx;
    unsigned long status_5xx;
    unsigned long status_otros;

    unsigned long total_bytes;

    double latencia_total;

    StatEntry ips[MAX_STATS_ENTRIES];
    int cantidad_ips;

    StatEntry urls[MAX_STATS_ENTRIES];
    int cantidad_urls;

    unsigned long registros_invalidos;

} Stats;

void stats_init(Stats *stats);

void stats_update(Stats *stats, const LogEntry *registro);

void stats_print(const Stats *stats);

#endif
