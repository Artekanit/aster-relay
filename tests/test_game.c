#include <string.h>

#include "routes.h"
#include "ui.h"

static void starts_and_renders(void)
{
    static uint32_t pixels[ASTER_PIXELS];
    AsterGame game;
    CHECK(aster_init(&game));
    const int32_t *state = aster_state(&game);
    CHECK(state[ASTER_PHASE] == ASTER_TITLE);
    CHECK(state[ASTER_BATTERY] == ASTER_CAPACITY_ONE);
    aster_draw(&game, pixels);
    uint32_t start_button_pixel = pixels[246 * ASTER_WIDTH + 87];
    CHECK(!aster_press(&game, -1, 0));
    CHECK(aster_press(&game, 160, 260));
    CHECK(state[ASTER_PHASE] == ASTER_PLAY);
    aster_draw(&game, pixels);
    CHECK(pixels[246 * ASTER_WIDTH + 87] != start_button_pixel);
    CHECK(aster_press(&game, 147, 414));
    CHECK(state[ASTER_X] == 2 && state[ASTER_Y] == 1);
    CHECK(aster_press(&game, 20 + 28 + 10, 108 + 28 + 10));
    CHECK(state[ASTER_X] == 1 && state[ASTER_Y] == 1);
    CHECK(aster_press(&game, 240, 418));
    CHECK(state[ASTER_BATTERY] == ASTER_CAPACITY_ONE);
    CHECK(!aster_action(&game, 99));
}

static void rejects_blocked_moves(void)
{
    AsterGame game;
    CHECK(aster_init(&game) && aster_action(&game, ASTER_ACT_ACCEPT));
    const int32_t *state = aster_state(&game);
    follow(&game, "UL");
    CHECK(state[ASTER_X] == 1 && state[ASTER_Y] == 1);
    CHECK(state[ASTER_BATTERY] == ASTER_CAPACITY_ONE);
    follow(&game, "DDDDDRRRRRRURUUU");
    CHECK(state[ASTER_X] == 8 && state[ASTER_Y] == 2);
    CHECK(state[ASTER_LEFT] == 1);
    int charge = state[ASTER_BATTERY];
    follow(&game, "U");
    CHECK(state[ASTER_Y] == 2 && state[ASTER_BATTERY] == charge);
}

static void fails_and_retries(void)
{
    AsterGame game;
    CHECK(aster_init(&game) && aster_action(&game, ASTER_ACT_ACCEPT));
    const int32_t *state = aster_state(&game);
    follow(&game, "DDDRRR");
    CHECK(state[ASTER_PHASE] == ASTER_SHORT_CIRCUIT);
    CHECK(state[ASTER_LEFT] == 2);
    CHECK(aster_action(&game, ASTER_ACT_ACCEPT));
    CHECK(state[ASTER_PHASE] == ASTER_PLAY);
    CHECK(state[ASTER_LEFT] == 3 && state[ASTER_BATTERY] == ASTER_CAPACITY_ONE);
    for (int i = 0; i < ASTER_CAPACITY_ONE; i += 2) {
        follow(&game, "RL");
    }
    CHECK(state[ASTER_PHASE] == ASTER_EMPTY && state[ASTER_BATTERY] == 0);
    CHECK(aster_action(&game, ASTER_ACT_ACCEPT));
    CHECK(state[ASTER_X] == 1 && state[ASTER_Y] == 1);
    CHECK(state[ASTER_BATTERY] == ASTER_CAPACITY_ONE);
}

static void wins_all_three_sectors(void)
{
    AsterGame game;
    CHECK(aster_init(&game) && aster_action(&game, ASTER_ACT_ACCEPT));
    const int32_t *state = aster_state(&game);
    for (int sector = 1; sector <= ASTER_LAST_SECTOR; ++sector) {
        int capacity = state[ASTER_CAPACITY];
        CHECK(state[ASTER_SECTOR] == sector && state[ASTER_PHASE] == ASTER_PLAY);
        follow(&game, routes[sector - 1]);
        CHECK(state[ASTER_LEFT] == 0);
        CHECK(state[ASTER_BATTERY] == capacity - (int)strlen(routes[sector - 1]));
        CHECK(state[ASTER_PHASE] == (sector == ASTER_LAST_SECTOR ? ASTER_WON : ASTER_CLEARED));
        CHECK(aster_action(&game, ASTER_ACT_ACCEPT));
    }
    CHECK(state[ASTER_SECTOR] == 1 && state[ASTER_PHASE] == ASTER_PLAY);
}

int main(void)
{
    starts_and_renders();
    rejects_blocked_moves();
    fails_and_retries();
    wins_all_three_sectors();
    return 0;
}
