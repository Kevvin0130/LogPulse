#include <ncurses.h>

int main(void)
{
    initscr();

    printw("LogPulse - Prueba de ncurses\n");
    printw("--------------------------------\n");
    printw("La interfaz de consola funciona.\n");
    printw("Presiona cualquier tecla para salir.\n");

    refresh();
    getch();

    endwin();

    return 0;
}
