#include <stdio.h>

#include "game.h"

static void print_game(const AsterGame *game)
{
    const int32_t *state = aster_state(game);
    static const char tiles[] = ".#*^>";
    static const char *const prompts[] = {
        "Collect every signal and reach the uplink. Press Enter to start.",
        "W A S D + Enter to move. R to reset. Q to quit.",
        "Sector clear. Press Enter to continue.",
        "Out of power. Press Enter to retry.",
        "Short circuit. Press Enter to retry.",
        "Relay online. Press Enter to play again.",
    };
    printf("\nASTER RELAY    Sector %d/%d    Charge %d    Signals %d/%d\n",
           (int)state[ASTER_SECTOR], ASTER_LAST_SECTOR, (int)state[ASTER_BATTERY],
           (int)(state[ASTER_TOTAL] - state[ASTER_LEFT]), (int)state[ASTER_TOTAL]);
    for (int y = 0; y < ASTER_ROWS; ++y) {
        for (int x = 0; x < ASTER_COLS; ++x) {
            int tile = state[y * ASTER_COLS + x];
            char icon = tiles[tile];
            if (state[ASTER_X] == x && state[ASTER_Y] == y) {
                icon = '@';
            } else if (tile == ASTER_TILE_GATE && state[ASTER_LEFT] == 0) {
                icon = 'O';
            }
            printf("%c ", icon);
        }
        putchar('\n');
    }
    puts(prompts[state[ASTER_PHASE]]);
    fputs("> ", stdout);
    fflush(stdout);
}

static int command(char key)
{
    switch (key) {
    case 'w': case 'W': return ASTER_ACT_UP;
    case 'a': case 'A': return ASTER_ACT_LEFT;
    case 's': case 'S': return ASTER_ACT_DOWN;
    case 'd': case 'D': return ASTER_ACT_RIGHT;
    case '\n': case '\r': case ' ': return ASTER_ACT_ACCEPT;
    case 'r': case 'R': return ASTER_ACT_RESET;
    default: return ASTER_ACT_NONE;
    }
}

int main(void)
{
    AsterGame game;
    if (!aster_init(&game)) {
        return 1;
    }

    char line[80];
    print_game(&game);
    while (fgets(line, sizeof line, stdin)) {
        if (line[0] == 'q' || line[0] == 'Q') {
            return 0;
        }
        int action = command(line[0]);
        if (action != ASTER_ACT_NONE && !aster_action(&game, action)) {
            return 1;
        }
        print_game(&game);
    }
    return 0;
}
