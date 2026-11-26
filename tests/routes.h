#ifndef ASTER_TEST_ROUTES_H
#define ASTER_TEST_ROUTES_H

#include "check.h"
#include "game.h"

static const char *const routes[] = {
    "DDDDDRRRRRRUUUUUR",
    "RRUUUUUDDRRDDDUUUUURRR",
    "LUUDDRRDDLLDURRDRRUUUUURRR",
};

static void follow(AsterGame *game, const char *path)
{
    while (*path) {
        int32_t action;
        switch (*path++) {
        case 'U': action = ASTER_ACT_UP; break;
        case 'L': action = ASTER_ACT_LEFT; break;
        case 'D': action = ASTER_ACT_DOWN; break;
        case 'R': action = ASTER_ACT_RIGHT; break;
        default: CHECK(false); return;
        }
        CHECK(aster_action(game, action));
    }
}

#endif
