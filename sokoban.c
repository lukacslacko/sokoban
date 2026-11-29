#include <curses.h>
#include <locale.h>

void mvhlinestr(int y, int x, const char* str, int n) {
    for (int i = 0; i < n; ++i) {
        mvaddstr(y, x + i, str);
    }
}

void mvvlinestr(int y, int x, const char* str, int n) {
    for (int i = 0; i < n; ++i) {
        mvaddstr(y + i, x, str);
    }
}

struct Room {
    bool exists;
    bool chest;
    bool target;
    bool player;
};

void make_no_room(struct Room* room) {
    room->exists = FALSE;
    room->chest = FALSE;
    room->target = FALSE;
    room->player = FALSE;
}

#define TARGET_COLOR 1

#define CELLW 3
#define CELLH 2

void cell(int row, int col, const char* sides[9], const struct Room* room) {
    const int w = CELLW;
    const int h = CELLH;
    int x = w * col;
    int y = h * row;
    mvaddstr(y, x, sides[0]);
    mvhlinestr(y, x + 1, sides[1], w - 1);
    mvaddstr(y, x + w, sides[2]);
    for (int i = 1; i < h; ++i) {
        y = h * row + i;
        mvaddstr(y, x, sides[3]);
        if (room->target) attron(COLOR_PAIR(TARGET_COLOR));
        mvhlinestr(y, x + 1, sides[4], w - 1);
        if (room->target) attroff(COLOR_PAIR(TARGET_COLOR));
        mvaddstr(y, x + w, sides[5]);        
    }
    y = h * row + h;
    mvaddstr(y, x, sides[6]);
    mvhlinestr(y, x + 1, sides[7], w - 1);
    mvaddstr(y, x + w, sides[8]);
    x = w * col;
    y = h * row;
    if (room->player) {
        if (room->target) attron(COLOR_PAIR(TARGET_COLOR));
        mvaddstr(y + h/2, x + w/2, "😀");
        if (room->target) attroff(COLOR_PAIR(TARGET_COLOR));
    }
    if (room->chest) {
        if (room->target) attron(COLOR_PAIR(TARGET_COLOR));
        mvaddstr(y + h/2, x + w/2, "📦");
        if (room->target) attroff(COLOR_PAIR(TARGET_COLOR));
    }
}

#define MAXW 100
#define MAXH 100

struct Level {
    struct Room rooms[MAXW][MAXH];
    int w;
    int h;
};

bool level_done(const struct Level* level) {
    for (int col = 0; col < level->w; ++col) {
        for (int row = 0; row < level->h; ++row) {
            if (level->rooms[col][row].target && !level->rooms[col][row].chest) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

const char* corner_char(bool tl, bool tr, bool bl, bool br) {
    int idx = ((int)tl) + (((int)tr) << 1) + (((int)bl) << 2) + (((int)br) << 3);
    const char* chars[16] = {
        "·", "┛", "┗", "━",
        "┓", "┃", "╋", "┏",
        "┏", "╋", "┃", "┗",
        "━", "┗", "┛", " "};
    return chars[idx];
}

const char* corner(bool exist[9], int idx) {
    return corner_char(exist[idx], exist[idx + 1], exist[idx + 3], exist[idx + 4]);
}

const char* wall(bool one, bool other, bool vertical) {
    if (one == other) {
        return " ";
    } else {
        if (!vertical) {
            return "┃";
        } else {
            return "━";
        }
    }
}

bool inside(int col, int row, const struct Level* level) {
    return col >= 0 && row >= 0 && col < level->w && row < level->h;
}

void status(const struct Level* level, int row, const char* msg) {
    mvprintw(CELLH * level->h + 1 + row, 1, msg);
}

void draw_level(const struct Level* level) {
    for (int row = 0; row < level->h; ++row) {
        for (int col = 0; col < level->w; ++col) {
            bool exist[9];
            int idx = 0;
            for (int drow = -1; drow <= 1; ++drow) {
                for (int dcol = -1; dcol <= 1; ++dcol) {
                    int c = col + dcol;
                    int r = row + drow;
                    if (!inside(c, r, level)) {
                        exist[idx++] = FALSE;
                    } else {
                        exist[idx++] = level->rooms[col + dcol][row + drow].exists;
                    }
                }
            }
            const char* chars[9] = {
                corner(exist, 0),
                wall(exist[1], exist[4], TRUE),
                corner(exist, 1),
                wall(exist[3], exist[4], FALSE),
                " ",
                wall(exist[4], exist[5], FALSE),
                corner(exist, 3),
                wall(exist[4], exist[7], TRUE),
                corner(exist, 4)
            };
            cell(row, col, chars, &level->rooms[col][row]);
        }
    }
    status(level, 0, "Q: quit   R: start");
    if (level_done(level)) {
        status(level, 1, "You won!");            
    }
}

bool push_box(int col, int row, int dcol, int drow, struct Level* level) {
    int newcol = col + dcol;
    int newrow = row + drow;
    if (!inside(newcol, newrow, level)) return FALSE;
    if (!level->rooms[newcol][newrow].exists) return FALSE;
    if (level->rooms[newcol][newrow].chest) {
        if (!push_box(newcol, newrow, dcol, drow, level)) return FALSE;
    }
    level->rooms[col][row].chest = FALSE;
    level->rooms[newcol][newrow].chest = TRUE;
    return TRUE;
}

bool move_player(int dcol, int drow, struct Level* level) {
    for (int row = 0; row < level->h; ++row) {
        for (int col = 0; col < level->w; ++col) {
            if (!level->rooms[col][row].player) continue;
            int newcol = col + dcol;
            int newrow = row + drow;
            if (!inside(newcol, newrow, level)) return FALSE;
            if (!level->rooms[newcol][newrow].exists) return FALSE;
            if (level->rooms[newcol][newrow].chest) {
                if (!push_box(newcol, newrow, dcol, drow, level)) {
                    return FALSE;
                }
            }
            level->rooms[newcol][newrow].player = TRUE;
            level->rooms[col][row].player = FALSE;
            return TRUE;
        }
    }
    return FALSE;
}

void empty_level(int w, int h, struct Level* level) {
    level->w = w;
    level->h = h;
    for (int col = 0; col < level->w; ++col) {
        for (int row = 0; row < level->h; ++row) {
            make_no_room(&level->rooms[col][row]);
        }
    }
}

void reset_level(struct Level* level) {
    empty_level(6, 6, level);
    
    level->rooms[1][1].exists = TRUE;
    level->rooms[1][1].player = TRUE;
    
    level->rooms[1][2].exists = TRUE;

    level->rooms[2][2].exists = TRUE;
    level->rooms[2][2].chest = TRUE;

    level->rooms[3][2].exists = TRUE;
    level->rooms[3][2].target = TRUE;

    level->rooms[4][3].exists = TRUE;
}

int main() {
    setlocale(LC_ALL, "");	// Draw unicode.

    initscr();
    cbreak();
    noecho();
    nonl();
    intrflush(stdscr, FALSE);
    keypad(stdscr, TRUE);

    raw();		// Get keypresses immediately.
    curs_set(0);	// Hide cursor.
    nodelay(stdscr, TRUE);	// Don't wait for keypresses.
    
    start_color();	// Use colors.
    use_default_colors();
    init_pair(TARGET_COLOR, -1, COLOR_GREEN);
    
    struct Level level;
    reset_level(&level);
    
    int ch = 0;
    while (TRUE) {
        if (ch != -1) {
            if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
            if (ch == KEY_UP || ch == 'w') move_player(0, -1, &level);
            if (ch == KEY_DOWN || ch == 's') move_player(0, 1, &level);
            if (ch == KEY_LEFT || ch =='a') move_player(-1, 0, &level);
            if (ch == KEY_RIGHT || ch =='d') move_player(1, 0, &level);
            if (ch == 'q') break;
            if (ch == 'r') reset_level(&level);
            clear();
            draw_level(&level);
            redrawwin(stdscr);
        }
        ch = getch();
    }

    endwin();
    return 0; 
}
