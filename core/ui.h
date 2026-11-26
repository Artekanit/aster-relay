#ifndef ASTER_UI_H
#define ASTER_UI_H

#include "game.h"

enum { ASTER_WIDTH = 320, ASTER_HEIGHT = 464, ASTER_PIXELS = ASTER_WIDTH * ASTER_HEIGHT };

void aster_draw(const AsterGame *game, uint32_t *pixels);
bool aster_press(AsterGame *game, int x, int y);

#endif
