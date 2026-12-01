#include "queue.h"

#include <string.h>

int queue_init(Queue *queue) {

    if (queue == NULL) {
        return -1;
    }

    memset(queue, 0, sizeof(Queue));

    if (pthread_mutex_init(&queue->mutex, NULL) != 0) {
        return -1;
    }

    if (pthread_cond_init(&queue->no_vacio, NULL) != 0) {
        pthread_mutex_destroy(&queue->mutex);
        return -1;
    }

    if (pthread_cond_init(&queue->no_lleno, NULL) != 0) {
        pthread_cond_destroy(&queue->no_vacio);
        pthread_mutex_destroy(&queue->mutex);
        return -1;
    }

    return 0;
}

int queue_push(Queue *queue, const LogEntry *registro) {

    if (queue == NULL || registro == NULL) {
        return -1;
    }

    pthread_mutex_lock(&queue->mutex);

    while (queue->cantidad == BUFFER_SIZE && !queue->terminado) {
        pthread_cond_wait(&queue->no_lleno, &queue->mutex);
    }

    if (queue->terminado) {
        pthread_mutex_unlock(&queue->mutex);
        return 0;
    }

    queue->buffer[queue->fin] = *registro;

    queue->fin = (queue->fin + 1) % BUFFER_SIZE;

    queue->cantidad++;

    pthread_cond_signal(&queue->no_vacio);

    pthread_mutex_unlock(&queue->mutex);

    return 1;
}

int queue_pop(Queue *queue, LogEntry *registro) {

    if (queue == NULL || registro == NULL) {
        return -1;
    }

    pthread_mutex_lock(&queue->mutex);

    while (queue->cantidad == 0 && !queue->terminado) {
        pthread_cond_wait(&queue->no_vacio, &queue->mutex);
    }

    if (queue->cantidad == 0 && queue->terminado) {
        pthread_mutex_unlock(&queue->mutex);
        return 0;
    }

    *registro = queue->buffer[queue->inicio];

    queue->inicio = (queue->inicio + 1) % BUFFER_SIZE;

    queue->cantidad--;

    pthread_cond_signal(&queue->no_lleno);

    pthread_mutex_unlock(&queue->mutex);

    return 1;
}

void queue_finish(Queue *queue) {

    if (queue == NULL) {
        return;
    }

    pthread_mutex_lock(&queue->mutex);

    queue->terminado = 1;

    pthread_cond_broadcast(&queue->no_vacio);
    pthread_cond_broadcast(&queue->no_lleno);

    pthread_mutex_unlock(&queue->mutex);
}

void queue_destroy(Queue *queue) {

    if (queue == NULL) {
        return;
    }

    pthread_cond_destroy(&queue->no_vacio);
    pthread_cond_destroy(&queue->no_lleno);
    pthread_mutex_destroy(&queue->mutex);
}
