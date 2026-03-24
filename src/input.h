#ifndef INPUT_H
#define INPUT_H

#include "game.h"

/*
 * Read one keypress via getch() (which has a 50ms timeout set in render_init).
 * Dispatches to the appropriate game_* function based on the key pressed.
 *
 * Returns 1 if the user requested quit, 0 otherwise.
 */
int input_handle(Game *g);

#endif /* INPUT_H */
