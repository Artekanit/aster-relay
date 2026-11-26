#ifndef ASTER_GAME_H
#define ASTER_GAME_H

#include "relay_rules.h"

typedef struct {
    Vm vm;
} AsterGame;

bool aster_init(AsterGame *game);
bool aster_action(AsterGame *game, int32_t action);
const int32_t *aster_state(const AsterGame *game);

#endif
