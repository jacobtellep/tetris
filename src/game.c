#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "game.h"
#include "pieces.h"

/* --- Timing ------------------------------------------------------------ */

long game_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)(ts.tv_sec * 1000L) + (long)(ts.tv_nsec / 1000000L);
}

/* --- Gravity speed ------------------------------------------------------ */

/*
 * Auto-drop interval in milliseconds for a given level.
 * Derived entirely from level so there's no need to store it in Game.
 */
static int gravity_for_level(int level) {
    int ms = BASE_GRAVITY_MS - (level - 1) * GRAVITY_STEP_MS;
    return ms < MIN_GRAVITY_MS ? MIN_GRAVITY_MS : ms;
}

/* --- Init --------------------------------------------------------------- */

void game_init(Game *g) {
    srand((unsigned int)time(NULL));
    memset(g, 0, sizeof(*g));

    g->level = 1;
    g->state = STATE_PLAYING;

    /* Seed next_id then call game_spawn_next to populate current and re-seed next_id */
    g->next_id = rand() % NUM_PIECES;
    game_spawn_next(g);
}

/* --- Collision detection ------------------------------------------------ */

int game_collides(const Game *g, int piece_id, int rotation, int col, int row) {
    for (int r = 0; r < PIECE_SIZE; r++) {
        for (int c = 0; c < PIECE_SIZE; c++) {
            if (!piece_shapes[piece_id][rotation][r][c])
                continue;

            int br = row + r;   /* board row */
            int bc = col + c;   /* board col */

            /* Left / right wall */
            if (bc < 0 || bc >= BOARD_COLS)
                return 1;
            /* Floor */
            if (br >= BOARD_ROWS)
                return 1;
            /* Cells above the top are allowed (piece spawns partially off-screen) */
            if (br < 0)
                continue;
            /* Occupied board cell */
            if (g->board[br][bc])
                return 1;
        }
    }
    return 0;
}

/* --- Movement ----------------------------------------------------------- */

int game_try_move(Game *g, int dcol, int drow) {
    int nc = g->current.col + dcol;
    int nr = g->current.row + drow;
    if (game_collides(g, g->current.piece_id, g->current.rotation, nc, nr))
        return 0;
    g->current.col = nc;
    g->current.row = nr;
    return 1;
}

/* --- Rotation with wall kicks ------------------------------------------ */

int game_try_rotate(Game *g, int direction) {
    int new_rot = (g->current.rotation + direction + NUM_ROTATIONS) % NUM_ROTATIONS;

    /*
     * Wall-kick sequence: try the un-kicked position first, then shift left,
     * right, further left, further right.  This matches the requirements for
     * ±1 and ±2 column kicks.
     */
    static const int kicks[] = {0, -1, 1, -2, 2};
    for (int k = 0; k < 5; k++) {
        int nc = g->current.col + kicks[k];
        if (!game_collides(g, g->current.piece_id, new_rot, nc, g->current.row)) {
            g->current.rotation = new_rot;
            g->current.col      = nc;
            return 1;
        }
    }
    return 0; /* all kicks failed */
}

/* --- Ghost piece -------------------------------------------------------- */

int game_ghost_row(const Game *g) {
    int ghost = g->current.row;
    while (!game_collides(g, g->current.piece_id, g->current.rotation,
                          g->current.col, ghost + 1)) {
        ghost++;
    }
    return ghost;
}

/* --- Locking ------------------------------------------------------------ */

void game_lock_piece(Game *g) {
    int color = piece_colors[g->current.piece_id];
    for (int r = 0; r < PIECE_SIZE; r++) {
        for (int c = 0; c < PIECE_SIZE; c++) {
            if (!piece_shapes[g->current.piece_id][g->current.rotation][r][c])
                continue;
            int br = g->current.row + r;
            int bc = g->current.col + c;
            /* Skip cells that are still above the visible board */
            if (br < 0 || br >= BOARD_ROWS || bc < 0 || bc >= BOARD_COLS)
                continue;
            g->board[br][bc] = color;
        }
    }
}

/* --- Scoring helper ----------------------------------------------------- */

/*
 * Standard Tetris line-clear scoring multiplied by current level:
 *   1 line  = 100 pts
 *   2 lines = 300 pts
 *   3 lines = 500 pts
 *   4 lines = 800 pts  (Tetris!)
 */
static void add_line_score(Game *g, int lines) {
    static const int base_pts[] = {0, 100, 300, 500, 800};
    if (lines < 1 || lines > 4)
        return;
    g->score += base_pts[lines] * g->level;
}

/* --- Line clearing ------------------------------------------------------ */

int game_clear_lines(Game *g) {
    int cleared = 0;

    /*
     * Scan from the bottom up.  When a full row is found, shift all rows
     * above it down by one and zero out the top row.  Re-check the same
     * row index after the shift (the loop does NOT decrement r in that case).
     */
    for (int r = BOARD_ROWS - 1; r >= 0; ) {
        int full = 1;
        for (int c = 0; c < BOARD_COLS; c++) {
            if (!g->board[r][c]) {
                full = 0;
                break;
            }
        }

        if (full) {
            /* Shift all rows above this one down */
            for (int rr = r; rr > 0; rr--)
                memcpy(g->board[rr], g->board[rr - 1], sizeof(g->board[0]));
            memset(g->board[0], 0, sizeof(g->board[0]));
            cleared++;
            /* Do not decrement r — re-check the same index after the shift */
        } else {
            r--;
        }
    }

    if (cleared > 0) {
        add_line_score(g, cleared);
        g->lines_cleared += cleared;

        /* Level up every LINES_PER_LEVEL lines (gravity speed is derived from level) */
        g->level = (g->lines_cleared / LINES_PER_LEVEL) + 1;
    }

    return cleared;
}

/* --- Spawning ----------------------------------------------------------- */

void game_spawn_next(Game *g) {
    g->current.piece_id = g->next_id;
    g->current.rotation = 0;
    g->current.col      = SPAWN_COL;
    g->current.row      = SPAWN_ROW;
    g->next_id          = rand() % NUM_PIECES;

    /* Reset the gravity timer so newly spawned piece gets a full interval */
    g->last_gravity_ms = game_now_ms();

    /* Game over if the spawn position is already occupied */
    if (game_collides(g, g->current.piece_id, g->current.rotation,
                      g->current.col, g->current.row)) {
        g->state = STATE_GAME_OVER;
    }
}

/* --- Internal helper ---------------------------------------------------- */

/* Lock the current piece, clear completed lines, and spawn the next piece. */
static void finalize_piece(Game *g) {
    game_lock_piece(g);
    game_clear_lines(g);
    game_spawn_next(g);
}

/* --- Gravity ------------------------------------------------------------ */

void game_tick_gravity(Game *g) {
    if (g->state != STATE_PLAYING)
        return;

    long now = game_now_ms();
    if (now - g->last_gravity_ms < gravity_for_level(g->level))
        return;

    g->last_gravity_ms = now;

    if (!game_try_move(g, 0, 1))
        finalize_piece(g);
}

/* --- Drop actions ------------------------------------------------------- */

void game_hard_drop(Game *g) {
    int ghost = game_ghost_row(g);

    /* Hard drop awards 2 points per row dropped */
    g->score      += (ghost - g->current.row) * 2;
    g->current.row = ghost;

    finalize_piece(g);
}

void game_soft_drop(Game *g) {
    /* Soft drop awards 1 point per row successfully moved */
    if (game_try_move(g, 0, 1))
        g->score++;
}
