#include <string.h>

#include "routes.h"

static uint32_t next_random(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *state = x;
}

static void check_invariants(const int32_t *state)
{
    CHECK(state[ASTER_SECTOR] >= 1 && state[ASTER_SECTOR] <= ASTER_LAST_SECTOR);
    CHECK(state[ASTER_PHASE] >= ASTER_TITLE && state[ASTER_PHASE] <= ASTER_WON);
    CHECK(state[ASTER_X] >= 0 && state[ASTER_X] < ASTER_COLS);
    CHECK(state[ASTER_Y] >= 0 && state[ASTER_Y] < ASTER_ROWS);
    CHECK(state[ASTER_BATTERY] >= 0 && state[ASTER_BATTERY] <= state[ASTER_CAPACITY]);

    int signals = 0;
    for (int i = 0; i < ASTER_GRID_END; ++i) {
        CHECK(state[i] >= ASTER_TILE_FLOOR && state[i] <= ASTER_TILE_GATE);
        signals += state[i] == ASTER_TILE_SIGNAL;
    }
    CHECK(signals == state[ASTER_LEFT] && signals <= state[ASTER_TOTAL]);
    int tile = state[state[ASTER_Y] * ASTER_COLS + state[ASTER_X]];
    CHECK(tile != ASTER_TILE_WALL && tile != ASTER_TILE_SIGNAL);
    if (state[ASTER_PHASE] == ASTER_SHORT_CIRCUIT) {
        CHECK(tile == ASTER_TILE_HAZARD);
    } else if (state[ASTER_PHASE] == ASTER_EMPTY) {
        CHECK(state[ASTER_BATTERY] == 0);
    } else if (state[ASTER_PHASE] == ASTER_CLEARED || state[ASTER_PHASE] == ASTER_WON) {
        CHECK(tile == ASTER_TILE_GATE && signals == 0);
    }
}

static void check_move(const int32_t *before, const int32_t *after, int32_t action)
{
    int x = before[ASTER_X] + (action == ASTER_ACT_RIGHT) - (action == ASTER_ACT_LEFT);
    int y = before[ASTER_Y] + (action == ASTER_ACT_DOWN) - (action == ASTER_ACT_UP);
    bool inside = x >= 0 && x < ASTER_COLS && y >= 0 && y < ASTER_ROWS;
    int tile = inside ? before[y * ASTER_COLS + x] : ASTER_TILE_WALL;
    if (tile == ASTER_TILE_WALL || (tile == ASTER_TILE_GATE && before[ASTER_LEFT] != 0)) {
        CHECK(memcmp(before, after, ASTER_ACTION * sizeof *before) == 0);
        return;
    }
    CHECK(after[ASTER_X] == x && after[ASTER_Y] == y);
    CHECK(after[ASTER_BATTERY] == before[ASTER_BATTERY] - 1);
    CHECK(after[ASTER_LEFT] == before[ASTER_LEFT] - (tile == ASTER_TILE_SIGNAL));
    CHECK(after[ASTER_SECTOR] == before[ASTER_SECTOR]);
    int phase = ASTER_PLAY;
    if (tile == ASTER_TILE_GATE) {
        phase = before[ASTER_SECTOR] == ASTER_LAST_SECTOR ? ASTER_WON : ASTER_CLEARED;
    } else if (tile == ASTER_TILE_HAZARD) {
        phase = ASTER_SHORT_CIRCUIT;
    } else if (before[ASTER_BATTERY] == 1) {
        phase = ASTER_EMPTY;
    }
    CHECK(after[ASTER_PHASE] == phase);
}

int main(void)
{
    for (uint32_t seed = 1; seed <= 200; ++seed) {
        uint32_t random = seed;
        AsterGame game;
        CHECK(aster_init(&game) && aster_action(&game, ASTER_ACT_ACCEPT));
        for (uint32_t level = 0; level < seed % ASTER_LAST_SECTOR; ++level) {
            follow(&game, routes[level]);
            CHECK(aster_action(&game, ASTER_ACT_ACCEPT));
        }
        const int32_t *state = aster_state(&game);
        for (unsigned step = 0; step < 250; ++step) {
            int32_t before[VM_CELLS];
            memcpy(before, state, sizeof before);
            unsigned sample = next_random(&random) % 20;
            int32_t action = sample < 16 ? ASTER_ACT_UP + (int32_t)(sample % 4) :
                             sample < 19 ? ASTER_ACT_ACCEPT : ASTER_ACT_RESET;
            CHECK(aster_action(&game, action));
            check_invariants(state);
            if (before[ASTER_PHASE] == ASTER_PLAY && sample < 16) {
                check_move(before, state, action);
            }
            if (action == ASTER_ACT_RESET && before[ASTER_PHASE] != ASTER_WON) {
                CHECK(state[ASTER_SECTOR] == before[ASTER_SECTOR]);
                CHECK(state[ASTER_LEFT] == state[ASTER_TOTAL]);
                CHECK(state[ASTER_BATTERY] == state[ASTER_CAPACITY]);
            }
        }
    }
    puts("Verified 50,000 generated commands across all three sectors.");
    return 0;
}
