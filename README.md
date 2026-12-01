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
