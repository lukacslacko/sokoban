#include <curses.h>

int main() {
    //setlocal(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    nonl();
    intrflush(stdscr, FALSE);
    keypad(stdscr, TRUE);
    raw();
    
    int ch = 0;
    while (ch != 'q') {
        ch = getch();
        printw("Hello world. %c\n", ch);
    }
    endwin();
    return 0; 
}
