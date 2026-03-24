#ifndef GAME_H
#define GAME_H

#include "pieces.h"

/* Board dimensions (standard Tetris) */
#define BOARD_COLS        10
#define BOARD_ROWS        20

/* Piece spawns with bounding-box top-left at this column (centres a 4-wide piece) */
#define SPAWN_COL         3
#define SPAWN_ROW         0

/* Lines before levelling up */
#define LINES_PER_LEVEL   10

/* Gravity interval at level 1 (ms); shrinks by GRAVITY_STEP_MS per level */
#define BASE_GRAVITY_MS   800
#define GRAVITY_STEP_MS    75
#define MIN_GRAVITY_MS     50

typedef enum {
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAME_OVER
} GameState;

typedef struct {
    int piece_id;   /* 0–6, maps to PIECE_I .. PIECE_L */
    int rotation;   /* 0–3 */
    int col;        /* board column of bounding-box left edge */
    int row;        /* board row of bounding-box top edge (may be negative at spawn) */
} ActivePiece;

typedef struct {
    /* board[row][col]: 0 = empty, 1–7 = locked piece color pair index */
    int board[BOARD_ROWS][BOARD_COLS];

    ActivePiece current;
    int         next_id;    /* piece_id of the upcoming piece shown in preview */

    int score;
    int level;
    int lines_cleared;

    long last_gravity_ms;   /* wall-clock timestamp of last gravity drop */

    GameState state;
} Game;

/* ---- Lifecycle ---- */
void game_init(Game *g);

/* ---- Timing ---- */
/* Returns monotonic wall-clock time in milliseconds */
long game_now_ms(void);

/* ---- Core logic ---- */

/* Returns 1 if piece (piece_id, rotation) at (col, row) overlaps walls or locked cells */
int  game_collides(const Game *g, int piece_id, int rotation, int col, int row);

/* Move current piece by (dcol, drow); returns 1 on success, 0 if blocked */
int  game_try_move(Game *g, int dcol, int drow);

/*
 * Rotate current piece by direction (+1 = CW, -1 = CCW).
 * Attempts up to 5 wall-kick offsets: 0, -1, +1, -2, +2 columns.
 * Returns 1 if rotation succeeded, 0 if all kicks failed.
 */
int  game_try_rotate(Game *g, int direction);

/* Compute the lowest row the current piece can reach (for ghost rendering) */
int  game_ghost_row(const Game *g);

/* Lock the current piece into the board */
void game_lock_piece(Game *g);

/*
 * Scan board for complete rows; remove them and shift everything above down.
 * Updates score, lines_cleared, level, and gravity_ms.
 * Returns the number of lines cleared.
 */
int  game_clear_lines(Game *g);

/*
 * Promote next_id to current piece at spawn position, generate a new next_id.
 * Sets state = STATE_GAME_OVER if spawn position is already occupied.
 */
void game_spawn_next(Game *g);

/*
 * Called once per frame: auto-drop the piece by one row if gravity_ms has
 * elapsed since the last drop.  On landing, locks, clears lines, spawns next.
 */
void game_tick_gravity(Game *g);

/*
 * Hard drop: move piece to ghost row, award 2 pts/row dropped, then lock,
 * clear lines, and spawn next piece.
 */
void game_hard_drop(Game *g);

/* Soft drop: attempt to move down one row; award 1 pt if successful */
void game_soft_drop(Game *g);

#endif /* GAME_H */
