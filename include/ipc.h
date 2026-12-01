#ifndef IPC_H
#define IPC_H

#define SHM_NAME "/logpulse_shared_memory"

typedef struct {

    int resultado;
    int proceso_hijo_terminado;

    char mensaje[128];

} SharedDataIPC;

#endif
