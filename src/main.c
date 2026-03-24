#include <stdlib.h>
#include <ncurses.h>

#include "game.h"
#include "render.h"
#include "input.h"

int main(void) {
    render_init();

    Game g;
    game_init(&g);

    /*
     * Main game loop.
     *
     * Each iteration:
     *  1. input_handle() calls getch(), which blocks for up to 50 ms
     *     (set by timeout(50) in render_init).  This caps the loop at ~20 fps
     *     while remaining responsive to keypresses.
     *  2. game_tick_gravity() checks the wall clock and auto-drops the piece
     *     only when the correct interval has elapsed — gravity is independent
     *     of the frame rate.
     *  3. render_frame() redraws everything.
     *
     * The loop exits when input_handle() returns 1 (user pressed Q) or when
     * the game state transitions to STATE_GAME_OVER.
     */
    int quit = 0;
    while (!quit && g.state != STATE_GAME_OVER) {
        quit = input_handle(&g);
        game_tick_gravity(&g);
        render_frame(&g);
    }

    if (!quit) {
        /* Show the game-over screen and wait for a final keypress to exit */
        render_frame(&g);
        timeout(-1); /* block indefinitely */
        getch();
    }

    render_cleanup();
    return EXIT_SUCCESS;
}
