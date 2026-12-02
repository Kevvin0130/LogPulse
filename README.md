# LogPulse

Analizador concurrente de logs de servidor web.

Proyecto final de Sistemas Operativos.

## Integrantes

- Integrante 1:
- Integrante 2:

## Tecnologías

- C11
- Linux / WSL2 Ubuntu
- POSIX
- pthread
- ncurses

## Objetivo

Analizar archivos de logs de servidores web y generar
estadísticas mediante procesos e hilos concurrentes.

## Estado

Proyecto en desarrollo.

## Generador de registros (loggen)

LogGen genera registros sinteticos de servidores web
para probar el analizador LogPulse.

### Compilacion

```bash
make loggen

## Motor de estadísticas

El módulo stats permite acumular información de los registros
interpretados por el parser.

Se calculan:

- Total de solicitudes.
- Clasificación de códigos HTTP 2xx, 3xx, 4xx y 5xx.
- Total de bytes.
- Latencia promedio general.
- IP más frecuentes.
- URL más solicitadas.
- URL con mayor latencia promedio.
- Registros inválidos.

### Prueba del módulo

Compilar:

    make stats_test

Generar archivo de prueba:

    ./loggen -r 0 -n 1000 -o logs/stats_test.log

Añadir registro inválido:

    echo "Linea invalida" >> logs/stats_test.log

Ejecutar:

    ./stats_test logs/stats_test.log

## Procesamiento concurrente

LogPulse implementa un modelo productor-consumidor
mediante hilos POSIX (pthread).

### Componentes

- Un hilo productor lee el archivo y utiliza el parser.
- Un buffer circular de tamaño limitado permite intercambiar registros.
- Tres hilos consumidores procesan los registros.
- Mutex protege el buffer y las estadísticas compartidas.
- Variables de condición coordinan al productor y consumidores.

### Sincronización

Se utilizan:

- pthread_mutex_t
- pthread_cond_t
- pthread_cond_wait
- pthread_cond_signal
- pthread_cond_broadcast

### Ejecutar la prueba

Compilar:

    make concurrent_test

Generar 10.000 registros:

    ./loggen -r 0 -n 10000 -o logs/concurrent_test.log

Ejecutar:

    ./concurrent_test logs/concurrent_test.log

Comparar con el procesamiento secuencial:

    ./stats_test logs/concurrent_test.log

## Procesos y memoria compartida (IPC)

LogPulse implementa una demostración de comunicación
entre procesos mediante:

- fork(): creación del proceso hijo.
- waitpid(): espera y recolección del estado del hijo.
- shm_open(): creación del objeto de memoria compartida.
- ftruncate(): establecimiento del tamaño.
- mmap(): mapeo de memoria compartida.
- munmap(): liberación del mapeo.
- shm_unlink(): eliminación del objeto compartido.

El proceso hijo realiza un cálculo y almacena el resultado
en memoria compartida. El proceso padre espera su finalización
y recupera los datos.

### Ejecutar la prueba

    make ipc_test
    ./ipc_test

## Monitoreo en vivo

LogPulse utiliza inotify para detectar modificaciones en archivos de
logs en Linux.

El monitor puede leer el contenido existente y detectar nuevas
líneas añadidas al archivo.

Eventos considerados:

- IN_MODIFY
- IN_MOVE_SELF
- IN_DELETE_SELF

Compilación:

    make live_monitor

Ejecución:

    ./live_monitor logs/access.log

## Monitoreo y rotacion de logs

LogPulse utiliza inotify para detectar modificaciones,
creaciones, eliminaciones y movimientos de archivos.

El monitor de rotacion observa el directorio del log
y detecta cuando el archivo activo es reemplazado.

Esto permite reabrir el nuevo archivo y continuar
el monitoreo sin reiniciar el programa.

Compilacion:

    make rotation_monitor

Ejecucion:

    ./rotation_monitor logs/access.log

## Dashboard interactivo

LogPulse cuenta con una interfaz interactiva desarrollada
con ncurses.

Permite visualizar:

- Solicitudes totales.
- Solicitudes por segundo.
- Códigos HTTP.
- Bytes procesados.
- Registros inválidos.
- Top 10 IP.
- Top 10 URLs.
- URLs con mayor latencia promedio.

Controles:

- q: salir
- p: pausar o reanudar
- e: exportar estadísticas a CSV

Compilación:

    make dashboard

Ejecución:

    ./dashboard logs/access.log

El dashboard actualiza sus estadísticas periódicamente
y permite exportarlas a results/dashboard_export.csv.
