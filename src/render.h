#ifndef RENDER_H
#define RENDER_H

#include "game.h"

/*
 * Terminal layout
 * ---------------
 * The board occupies columns [BOARD_LEFT .. BOARD_LEFT + BOARD_COLS*2] and
 * rows [BOARD_TOP .. BOARD_TOP + BOARD_ROWS].  Each board cell is 2 characters
 * wide so it looks roughly square in a typical terminal font.
 *
 * A 1-character border surrounds the board.  The info/HUD panel sits to the
 * right with a small gap.
 *
 *  Col 0                    Col 22  Col 26
 *  +-------- board ---------+       +--- HUD ---+
 *  | 10 cols × 2 chars each |       | TETRIS    |
 *  | 20 rows                |       | Score:... |
 *  +------------------------+       | Level:... |
 *                                   | Lines:... |
 *                                   | NEXT:     |
 *                                   | [preview] |
 *                                   | Controls  |
 *
 * Minimum terminal size required: 24 rows × 50 cols.
 */

#define BOARD_TOP   1           /* screen row of top border */
#define BOARD_LEFT  1           /* screen col of left border */
#define HUD_COL     (BOARD_LEFT + BOARD_COLS * 2 + 4)   /* screen col for HUD */

/* ncurses color pair assignments */
#define CP_I      1
#define CP_O      2
#define CP_T      3
#define CP_S      4
#define CP_Z      5
#define CP_J      6
#define CP_L      7
#define CP_UI     8   /* UI chrome / text */

/* One-time ncurses setup */
void render_init(void);

/* Teardown ncurses */
void render_cleanup(void);

/* Full frame redraw (called every loop iteration) */
void render_frame(const Game *g);

#endif /* RENDER_H */
