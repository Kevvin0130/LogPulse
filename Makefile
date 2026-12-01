CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -pthread -Iinclude

all: loggen parser_test stats_test prueba_entorno prueba_ncurses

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
	rm -f loggen parser_test stats_test prueba_entorno prueba_ncurses logpulse *.o src/*.o

.PHONY: all gen run test_parser test_stats clean

stats_test: src/parser.c src/stats.c src/prueba_estadisticas.c include/parser.h include/stats.h
	$(CC) $(CFLAGS) src/parser.c src/stats.c src/prueba_estadisticas.c -o stats_test

test_stats: stats_test
	./stats_test logs/access.log
