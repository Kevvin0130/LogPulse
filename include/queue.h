#ifndef QUEUE_H
#define QUEUE_H

#include "parser.h"

#include <pthread.h>

#define BUFFER_SIZE 100

typedef struct {

    LogEntry buffer[BUFFER_SIZE];

    int inicio;
    int fin;
    int cantidad;

    int terminado;

    pthread_mutex_t mutex;

    pthread_cond_t no_vacio;
    pthread_cond_t no_lleno;

} Queue;

int queue_init(Queue *queue);

int queue_push(Queue *queue, const LogEntry *registro);

int queue_pop(Queue *queue, LogEntry *registro);

void queue_finish(Queue *queue);

void queue_destroy(Queue *queue);

#endif
