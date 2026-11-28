#include <curses.h>

void cell(int row, int col, chtype sides[9]) {
    int w = 5;
    int h = 4;
    int x = w * col;
    int y = h * row;
    mvaddch(y, x, sides[0]);
    mvhline(y, x + 1, sides[1], w - 2);
    mvaddch(y, x + w - 1, sides[2]);
    for (int i = 1; i < h - 1; ++i) {
        y = h * row + i;
        mvaddch(y, x, sides[3]);
        mvhline(y, x + 1, sides[4], w - 2);
        mvaddch(y, x + w - 1, sides[5]);        
    }
    y = h * row + h - 1;
    mvaddch(y, x, sides[6]);
    mvhline(y, x + 1, sides[7], w - 2);
    mvaddch(y, x + w - 1, sides[8]);
}

int main() {
    initscr();
    cbreak();
    noecho();
    nonl();
    intrflush(stdscr, FALSE);
    keypad(stdscr, TRUE);

    raw();		// Get keypresses immediately.
    curs_set(0);	// Hide cursor.
    
    int ch = 0;
    while (ch != 'q') {
        ch = getch();
        mvprintw(10, 4, "Hello world %c", ch);
        mvhline(11, 5, 0, 20);
        chtype ch[9] = {'0', '1', '2', '3', '4', '5', '6', '7', '8'};
        cell(1, 1, ch);
    }

    endwin();
    return 0; 
}
