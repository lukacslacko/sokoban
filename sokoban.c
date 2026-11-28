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

#define MAXW 100
#define MAXH 100

struct Room {
    bool exists;
};

struct Level {
    // First and last entries must not be used.
    struct Room rooms[MAXW][MAXH];
    int w;
    int h;
};

chtype corner_char(bool tl, bool tr, bool bl, bool br) {
    int idx = ((int)tl) + (((int)tr) << 1) + (((int)bl) << 2) + (((int)br) << 3);
    const chtype chars[16] = {
        '+', ACS_LRCORNER, ACS_LLCORNER, ACS_HLINE, 
        ACS_URCORNER, ACS_VLINE, ACS_PLUS, ACS_ULCORNER,
        ACS_ULCORNER, ACS_PLUS, ACS_VLINE, ACS_LLCORNER,
        ACS_HLINE, ACS_LLCORNER, ACS_LRCORNER, ' '};
    return chars[idx];
}

chtype corner(bool exist[9], int idx) {
    return corner_char(exist[idx], exist[idx + 1], exist[idx + 3], exist[idx + 4]);
}

chtype wall(bool one, bool other, bool vertical) {
    if (one == other) {
        return ' ';
    } else {
        if (!vertical) {
            return ACS_VLINE;
        } else {
            return ACS_HLINE;
        }
    }
}

void draw_level(const struct Level* level) {
    for (int row = 1; row < level->h - 1; ++row) {
        for (int col = 1; col < level->w - 1; ++col) {
            bool exist[9];
            int idx = 0;
            for (int drow = -1; drow <= 1; ++drow) {
                for (int dcol = -1; dcol <= 1; ++dcol) {
                    exist[idx++] = level->rooms[col + dcol][row + drow].exists;
                }
            }
            chtype chars[9] = {
                corner(exist, 0),
                wall(exist[1], exist[4], TRUE),
                corner(exist, 1),
                wall(exist[3], exist[4], FALSE),
                ' ',
                wall(exist[4], exist[5], FALSE),
                corner(exist, 4),
                wall(exist[4], exist[7], TRUE),
                corner(exist, 5)
            };
            cell(row, col, chars);
        }
    }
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
    
    struct Level level;
    level.w = 5;
    level.h = 5;
    for (int col = 0; col < level.w; ++col) {
        for (int row = 0; row < level.h; ++row) {
            level.rooms[col][row].exists = FALSE;
        }
    }
    level.rooms[1][1].exists = TRUE;
    level.rooms[1][2].exists = TRUE;
    level.rooms[2][2].exists = TRUE;
    
    int ch = 0;
    while (ch != 'q') {
        ch = getch();
/*        mvprintw(10, 4, "Hello world %c", ch);
        mvhline(11, 5, 0, 20);
        chtype ch[9] = {ACS_ULCORNER, ACS_HLINE, ACS_URCORNER, ACS_VLINE, ACS_PLUS, ACS_VLINE, ACS_LLCORNER, ACS_HLINE, ACS_LRCORNER};
        cell(1, 1, ch);
        printw("%x", ACS_ULCORNER);
*/        
        draw_level(&level);
    }

    endwin();
    return 0; 
}
