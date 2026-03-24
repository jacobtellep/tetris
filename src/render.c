#include <ncurses.h>
#include <stdio.h>
#include <string.h>

#include "render.h"
#include "game.h"
#include "pieces.h"

/* ---- Setup / teardown -------------------------------------------------- */

void render_init(void) {
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);

    /*
     * timeout(50) makes getch() return ERR after 50 ms if no key is pressed.
     * This drives the ~20 fps game loop; gravity itself is wall-clock based
     * and independent of this interval.
     */
    timeout(50);

    if (has_colors()) {
        start_color();
        /*
         * Pieces: bright foreground on black background.
         * We use bold+color to get "bright" variants on most terminals.
         */
        init_pair(CP_I,    COLOR_CYAN,    COLOR_BLACK);
        init_pair(CP_O,    COLOR_YELLOW,  COLOR_BLACK);
        init_pair(CP_T,    COLOR_MAGENTA, COLOR_BLACK);
        init_pair(CP_S,    COLOR_GREEN,   COLOR_BLACK);
        init_pair(CP_Z,    COLOR_RED,     COLOR_BLACK);
        init_pair(CP_J,    COLOR_BLUE,    COLOR_BLACK);
        init_pair(CP_L,    COLOR_WHITE,   COLOR_BLACK);
        init_pair(CP_UI,   COLOR_WHITE,   COLOR_BLACK);
    }
}

void render_cleanup(void) {
    endwin();
}

/* ---- Drawing helpers --------------------------------------------------- */

/*
 * Convert board (row, col) to screen (y, x).
 * The board interior starts one row below BOARD_TOP (the border row) and
 * one column right of BOARD_LEFT.  Each board column is 2 chars wide.
 */
static void board_to_screen(int brow, int bcol, int *sy, int *sx) {
    *sy = BOARD_TOP + 1 + brow;
    *sx = BOARD_LEFT + 1 + bcol * 2;
}

/* Draw a filled 2-char-wide block with the given color pair */
static void draw_block(int sy, int sx, int cp) {
    attron(COLOR_PAIR(cp) | A_BOLD);
    mvprintw(sy, sx, "[]");
    attroff(COLOR_PAIR(cp) | A_BOLD);
}

/* Draw a ghost block (dim outline showing drop destination) */
static void draw_ghost_block(int sy, int sx) {
    attron(COLOR_PAIR(CP_UI) | A_DIM);
    mvprintw(sy, sx, "::");
    attroff(COLOR_PAIR(CP_UI) | A_DIM);
}

/* Draw an empty board cell (two spaces, ensures clean erasure) */
static void draw_empty(int sy, int sx) {
    mvprintw(sy, sx, "  ");
}

/* ---- Board border ------------------------------------------------------ */

static void draw_border(void) {
    attron(COLOR_PAIR(CP_UI));

    /* Top edge */
    mvprintw(BOARD_TOP, BOARD_LEFT, "+");
    for (int c = 0; c < BOARD_COLS; c++)
        mvprintw(BOARD_TOP, BOARD_LEFT + 1 + c * 2, "--");
    mvprintw(BOARD_TOP, BOARD_LEFT + 1 + BOARD_COLS * 2, "+");

    /* Side edges */
    for (int r = 0; r < BOARD_ROWS; r++) {
        mvprintw(BOARD_TOP + 1 + r, BOARD_LEFT, "|");
        mvprintw(BOARD_TOP + 1 + r, BOARD_LEFT + 1 + BOARD_COLS * 2, "|");
    }

    /* Bottom edge */
    int bot = BOARD_TOP + 1 + BOARD_ROWS;
    mvprintw(bot, BOARD_LEFT, "+");
    for (int c = 0; c < BOARD_COLS; c++)
        mvprintw(bot, BOARD_LEFT + 1 + c * 2, "--");
    mvprintw(bot, BOARD_LEFT + 1 + BOARD_COLS * 2, "+");

    attroff(COLOR_PAIR(CP_UI));
}

/* ---- Board cells (locked pieces) --------------------------------------- */

static void draw_board(const Game *g) {
    for (int r = 0; r < BOARD_ROWS; r++) {
        for (int c = 0; c < BOARD_COLS; c++) {
            int sy, sx;
            board_to_screen(r, c, &sy, &sx);
            if (g->board[r][c])
                draw_block(sy, sx, g->board[r][c]);
            else
                draw_empty(sy, sx);
        }
    }
}

/* ---- Ghost piece ------------------------------------------------------- */

static void draw_ghost(const Game *g) {
    int ghost = game_ghost_row(g);

    /* Skip if ghost is at the same position as the live piece */
    if (ghost == g->current.row)
        return;

    for (int r = 0; r < PIECE_SIZE; r++) {
        for (int c = 0; c < PIECE_SIZE; c++) {
            if (!piece_shapes[g->current.piece_id][g->current.rotation][r][c])
                continue;

            int br = ghost + r;
            int bc = g->current.col + c;

            if (br < 0 || br >= BOARD_ROWS || bc < 0 || bc >= BOARD_COLS)
                continue;
            if (g->board[br][bc])
                continue; /* don't overdraw locked cells */

            int sy, sx;
            board_to_screen(br, bc, &sy, &sx);
            draw_ghost_block(sy, sx);
        }
    }
}

/* ---- Active (falling) piece ------------------------------------------- */

static void draw_current(const Game *g) {
    int cp = piece_colors[g->current.piece_id];

    for (int r = 0; r < PIECE_SIZE; r++) {
        for (int c = 0; c < PIECE_SIZE; c++) {
            if (!piece_shapes[g->current.piece_id][g->current.rotation][r][c])
                continue;

            int br = g->current.row + r;
            int bc = g->current.col + c;

            if (br < 0 || br >= BOARD_ROWS || bc < 0 || bc >= BOARD_COLS)
                continue;

            int sy, sx;
            board_to_screen(br, bc, &sy, &sx);
            draw_block(sy, sx, cp);
        }
    }
}

/* ---- Next-piece preview ------------------------------------------------ */

static void draw_next(const Game *g) {
    int hx = HUD_COL;
    int hy = BOARD_TOP;

    attron(COLOR_PAIR(CP_UI) | A_BOLD);
    mvprintw(hy, hx, "NEXT:");
    attroff(COLOR_PAIR(CP_UI) | A_BOLD);

    /* Clear the preview area (PIECE_SIZE rows × PIECE_SIZE*2 chars wide) */
    for (int r = 0; r < PIECE_SIZE; r++)
        mvhline(hy + 1 + r, hx, ' ', PIECE_SIZE * 2);

    int cp = piece_colors[g->next_id];
    for (int r = 0; r < PIECE_SIZE; r++) {
        for (int c = 0; c < PIECE_SIZE; c++) {
            if (!piece_shapes[g->next_id][0][r][c])
                continue;
            draw_block(hy + 1 + r, hx + c * 2, cp);
        }
    }
}

/* ---- HUD (score / level / lines) --------------------------------------- */

static void draw_hud(const Game *g) {
    int hx = HUD_COL;
    int hy = BOARD_TOP + 6; /* below next-piece preview */

    attron(COLOR_PAIR(CP_UI));

    mvprintw(hy + 0, hx, "SCORE");
    mvprintw(hy + 1, hx, "%-9d", g->score);

    mvprintw(hy + 3, hx, "LEVEL");
    mvprintw(hy + 4, hx, "%-9d", g->level);

    mvprintw(hy + 6, hx, "LINES");
    mvprintw(hy + 7, hx, "%-9d", g->lines_cleared);

    mvprintw(hy + 9,  hx, "CONTROLS");
    mvprintw(hy + 10, hx, "\u2190\u2192  move");
    mvprintw(hy + 11, hx, "\u2191   rotate");
    mvprintw(hy + 12, hx, "\u2193   soft drop");
    mvprintw(hy + 13, hx, "SPC hard drop");
    mvprintw(hy + 14, hx, "P   pause");
    mvprintw(hy + 15, hx, "Q   quit");

    attroff(COLOR_PAIR(CP_UI));
}

/* ---- Overlay messages -------------------------------------------------- */

static void draw_overlay_box(int center_row, const char *lines[], int nlines) {
    /* Find the widest line */
    int w = 0;
    for (int i = 0; i < nlines; i++) {
        int l = (int)strlen(lines[i]);
        if (l > w) w = l;
    }
    w += 4; /* 2-char padding each side */

    int sx = BOARD_LEFT + 1 + (BOARD_COLS * 2 - w) / 2;

    attron(COLOR_PAIR(CP_UI) | A_BOLD | A_REVERSE);

    /* Top border of box */
    mvprintw(center_row - 1, sx, "+");
    mvhline(center_row - 1, sx + 1, '-', w - 2);
    mvprintw(center_row - 1, sx + w - 1, "+");

    /* Text lines */
    for (int i = 0; i < nlines; i++) {
        int row = center_row + i;
        int pad = (w - 2 - (int)strlen(lines[i])) / 2;
        mvprintw(row, sx, "|");
        mvhline(row, sx + 1, ' ', w - 2);
        mvprintw(row, sx + 1 + pad, "%s", lines[i]);
        mvprintw(row, sx + w - 1, "|");
    }

    /* Bottom border of box */
    int bot = center_row + nlines;
    mvprintw(bot, sx, "+");
    mvhline(bot, sx + 1, '-', w - 2);
    mvprintw(bot, sx + w - 1, "+");

    attroff(COLOR_PAIR(CP_UI) | A_BOLD | A_REVERSE);
}

static void draw_paused(void) {
    const char *lines[] = {"PAUSED", "P to resume"};
    draw_overlay_box(BOARD_TOP + BOARD_ROWS / 2, lines, 2);
}

static void draw_game_over(const Game *g) {
    /* Format the final score into a static buffer for the overlay */
    static char score_line[32];
    snprintf(score_line, sizeof(score_line), "Score: %d", g->score);

    const char *lines[] = {"GAME  OVER", score_line, "Q to quit"};
    draw_overlay_box(BOARD_TOP + BOARD_ROWS / 2 - 1, lines, 3);
}

/* ---- Terminal size check ----------------------------------------------- */

static void draw_size_warning(void) {
    mvprintw(0, 0, "Terminal too small! Need 24x50 minimum.");
}

/* ---- Public render_frame ---------------------------------------------- */

void render_frame(const Game *g) {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    erase();

    if (rows < 24 || cols < 50) {
        draw_size_warning();
        refresh();
        return;
    }

    draw_border();
    draw_board(g);

    if (g->state != STATE_GAME_OVER) {
        draw_ghost(g);
        draw_current(g);
    }

    draw_next(g);
    draw_hud(g);

    if (g->state == STATE_PAUSED)
        draw_paused();
    else if (g->state == STATE_GAME_OVER)
        draw_game_over(g);

    refresh();
}
