#ifndef PIECES_H
#define PIECES_H

#define NUM_PIECES    7
#define NUM_ROTATIONS 4
#define PIECE_SIZE    4

/* Piece type indices */
#define PIECE_I 0
#define PIECE_O 1
#define PIECE_T 2
#define PIECE_S 3
#define PIECE_Z 4
#define PIECE_J 5
#define PIECE_L 6

/*
 * piece_shapes[piece_id][rotation][row][col]
 * 1 = filled cell, 0 = empty
 * Rotation 0 is spawn orientation; each subsequent rotation is 90° clockwise.
 */
extern const int piece_shapes[NUM_PIECES][NUM_ROTATIONS][PIECE_SIZE][PIECE_SIZE];

/* ncurses color pair index for each piece type (1–7) */
extern const int piece_colors[NUM_PIECES];

#endif /* PIECES_H */
