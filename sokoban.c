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
        mvprintw(10, 4, "Hello world %c", ch);
    }
    endwin();
    return 0; 
}
