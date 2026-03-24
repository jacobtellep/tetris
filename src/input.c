#include <ncurses.h>

#include "input.h"
#include "game.h"

int input_handle(Game *g) {
    int ch = getch(); /* blocks for up to 50 ms (timeout set in render_init) */

    if (ch == ERR)
        return 0; /* no key within timeout — normal tick, not a quit */

    /* Q / q always quits, regardless of game state */
    if (ch == 'q' || ch == 'Q')
        return 1;

    /* P / p toggles pause (only while playing or paused, not after game over) */
    if ((ch == 'p' || ch == 'P') && g->state != STATE_GAME_OVER) {
        if (g->state == STATE_PLAYING) {
            g->state = STATE_PAUSED;
        } else if (g->state == STATE_PAUSED) {
            g->state = STATE_PLAYING;
            /*
             * Reset the gravity timer after unpausing so the piece doesn't
             * immediately drop — the timer was accumulating while paused.
             */
            g->last_gravity_ms = game_now_ms();
        }
        return 0;
    }

    /* All other keys are only meaningful while actively playing */
    if (g->state != STATE_PLAYING)
        return 0;

    switch (ch) {
        case KEY_LEFT:
            game_try_move(g, -1, 0);
            break;

        case KEY_RIGHT:
            game_try_move(g, 1, 0);
            break;

        case KEY_DOWN:
            game_soft_drop(g);
            break;

        case KEY_UP:
            game_try_rotate(g, 1);  /* clockwise */
            break;

        case 'z': case 'Z':
            game_try_rotate(g, -1); /* counter-clockwise */
            break;

        case ' ':
            game_hard_drop(g);
            break;

        default:
            break;
    }

    return 0;
}
