#include <curses.h>
#include <locale.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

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
        "┏", "╋", "┃", "┓",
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

bool generate_level(int w, int h, int num_chests, int steps, struct Level* level) {
    /*
    Place chests randomly, place player randomly beside one chest, pull chests randomly,
    keep track which cells are visited along the way.
    */
    empty_level(w, h, level);
    
    int chest_row[num_chests];
    int chest_col[num_chests];
    int chest_steps[num_chests];
    int player_row, player_col;
    
    printf("A\n");
    
    // Place chests at their targets.
    for (int i = 0; i < num_chests; ++i) {
        while (TRUE) {
            int row = random() % h;
            int col = random() % w;
            if (level->rooms[col][row].chest) continue;
            level->rooms[col][row].target = TRUE;
            level->rooms[col][row].chest = TRUE;
            level->rooms[col][row].exists = TRUE;
            chest_row[i] = row;
            chest_col[i] = col;
            chest_steps[i] = 0;
            break;
        }
    }
    
    printf("B\n");
    
    // Place the player at their winning position.
    while (TRUE) {
        int row = random() % h;
        int col = random() % w;
        if (level->rooms[col][row].chest) continue;
        int drow[4] = {0, 0, 1, -1};
        int dcol[4] = {1, -1, 0, 0};
        bool has_chest_neighbor = FALSE;
        bool has_empty_neighbor = FALSE;
        for (int i = 0; i < 4; ++i) {
            int nrow = row + drow[i];
            int ncol = col + dcol[i];
            if (!inside(ncol, nrow, level)) continue;
            if (level->rooms[ncol][nrow].chest) {
                has_chest_neighbor = TRUE;
            } else {
                has_empty_neighbor = TRUE;
            }
        }
        if (!has_chest_neighbor || !has_empty_neighbor) continue;
        level->rooms[col][row].exists = TRUE;
        level->rooms[col][row].player = TRUE;
        player_row = row;
        player_col = col;
        break;
    }
    
    // Now drag chests away from their targets.
    for (int infinite_loop = 0; infinite_loop < 1000*1000*100; ++infinite_loop) {
        // printf("looping... %d  chest_steps[0] %d\n", infinite_loop, chest_steps[0]);
        // We are good if no chest is on a target and all chests moved enough.
        bool done = TRUE;
        for (int i = 0; i < num_chests; ++i) {
            if (level->rooms[chest_col[i]][chest_row[i]].target) done = FALSE;
            if (chest_steps[i] < steps) done = FALSE;
        }
        if (done) return TRUE;
        
        // Move randomly. If can pull chests, pull some randomly.
        int drow[4] = {0, 0, -1, 1};
        int dcol[4] = {-1, 1, 0, 0};
        int idx = random() % 4;
        int newrow = player_row + drow[idx];
        int newcol = player_col + dcol[idx];
        if (!inside(newcol, newrow, level)) continue;
        
        // Need to pull into an empty cell.
        if (level->rooms[newcol][newrow].chest) continue;
        
        // We prefer to move to an already existing place.
        if (!level->rooms[newcol][newrow].exists) {
            if (random() % 5) continue;
        }
        
        // OK, we can come here.
        // Let's count how many chests we might be pulling.
        int num_pullable_chests = 0;
        int maybe_chest_col = player_col - dcol[idx];
        int maybe_chest_row = player_row - drow[idx];
        while (TRUE) {
            if (!inside(maybe_chest_col, maybe_chest_row, level)) break;
            if (!level->rooms[maybe_chest_col][maybe_chest_row].chest) break;
            ++num_pullable_chests;
            maybe_chest_col -= dcol[idx];
            maybe_chest_row -= drow[idx];
        }
        
        // Let's now decide how many chests to pull with us. Bias towards many.
        int num_chests_pulled = 0;
        for (int i = 0; i < num_pullable_chests; ++i) {
            if (random() % 5) {
                ++num_chests_pulled;
            } else {
                break;
            }
        }
        
        // Let's pull the chests.
        for (int i = 1; i <= num_chests_pulled; ++i) {
            int row = player_row - i * drow[idx];
            int col = player_col - i * dcol[idx];
            for (int chest = 0; chest < num_chests; ++chest) {
                if (chest_row[chest] == row && chest_col[chest] == col) {
                    level->rooms[col][row].chest = FALSE;
                    level->rooms[col + dcol[idx]][row + drow[idx]].chest = TRUE;
                    chest_row[chest] += drow[idx];
                    chest_col[chest] += dcol[idx];
                    ++chest_steps[chest];
                    break; 
                }
            }
        }

        // Let's move.
        level->rooms[player_col][player_row].player = FALSE;
        player_row = newrow;
        player_col = newcol;
        level->rooms[player_col][player_row].exists = TRUE;
        level->rooms[player_col][player_row].player = TRUE;        
    }
    
    return FALSE;
}

int main() {
    int seed = time(NULL);
    if (seed < 0) seed = -seed;
    seed = seed % 1000000;
    printf("seed %d\n", seed);
    srandom(seed);
    struct Level level;
    if (!generate_level(6, 6, 3, 2, &level)) return 42;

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
