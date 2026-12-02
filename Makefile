CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -pthread -Iinclude

all: loggen parser_test stats_test concurrent_test ipc_test sem_test pipe_test benchmark_test live_monitor rotacion_monitor dashboard prueba_entorno prueba_ncurses

loggen: src/loggen.c
	$(CC) $(CFLAGS) src/loggen.c -o loggen

prueba_entorno: src/prueba_entorno.c
	$(CC) $(CFLAGS) src/prueba_entorno.c -o prueba_entorno

prueba_ncurses: src/prueba_ncurses.c
	$(CC) $(CFLAGS) src/prueba_ncurses.c -o prueba_ncurses -lncurses

parser_test: src/parser.c src/prueba_parser.c include/parser.h
	$(CC) $(CFLAGS) src/parser.c src/prueba_parser.c -o parser_test

test_parser: parser_test
	./parser_test

gen: loggen
	./loggen

run: prueba_entorno
	./prueba_entorno

clean:
	rm -f loggen parser_test stats_test concurrent_test ipc_test sem_test pipe_test benchmark_test live_monitor rotacion_monitor dashboard prueba_entorno prueba_ncurses logpulse *.o src/*.o

.PHONY: all gen run test_parser test_stats test_concurrent test_ipc test_sem test_pipe test_benchmark test_live test_rotation test_dashboard clean

stats_test: src/parser.c src/stats.c src/prueba_estadisticas.c include/parser.h include/stats.h
	$(CC) $(CFLAGS) src/parser.c src/stats.c src/prueba_estadisticas.c -o stats_test

test_stats: stats_test
	./stats_test logs/access.log

concurrent_test: src/parser.c src/stats.c src/queue.c src/prueba_concurrente.c include/parser.h include/stats.h include/queue.h
	$(CC) $(CFLAGS) src/parser.c src/stats.c src/queue.c src/prueba_concurrente.c -o concurrent_test

test_concurrent: concurrent_test
	./concurrent_test logs/access.log

ipc_test: src/prueba_ipc.c include/ipc.h
	$(CC) $(CFLAGS) src/prueba_ipc.c -o ipc_test

test_ipc: ipc_test
	./ipc_test

sem_test: src/prueba_semaforo.c
	$(CC) $(CFLAGS) src/prueba_semaforo.c -o sem_test

test_sem: sem_test
	./sem_test

pipe_test: src/prueba_pipe.c
	$(CC) $(CFLAGS) src/prueba_pipe.c -o pipe_test

test_pipe: pipe_test
	./pipe_test

benchmark_test: src/benchmark_lectura.c
	$(CC) $(CFLAGS) src/benchmark_lectura.c -o benchmark_test

test_benchmark: benchmark_test
	./benchmark_test logs/benchmark.log

live_monitor: src/monitor_live.c
	$(CC) $(CFLAGS) src/monitor_live.c -o live_monitor

test_live: live_monitor
	./live_monitor logs/access.log

rotation_monitor: src/monitor_rotacion.c
	$(CC) $(CFLAGS) src/monitor_rotacion.c -o rotation_monitor

test_rotation: rotation_monitor
	./rotation_monitor logs/access.log

dashboard: src/dashboard.c src/parser.c src/stats.c include/parser.h include/stats.h
	$(CC) $(CFLAGS) src/dashboard.c src/parser.c src/stats.c -o dashboard -lncurses

test_dashboard: dashboard
	./dashboard logs/access.log
