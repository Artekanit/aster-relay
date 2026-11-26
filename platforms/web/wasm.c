#include "ui.h"

#define WASM_EXPORT(name) __attribute__((export_name(name)))

static AsterGame game;
static uint32_t pixels[ASTER_PIXELS];

WASM_EXPORT("init")
int web_init(void)
{
    return aster_init(&game);
}

WASM_EXPORT("action")
int web_action(int action)
{
    return aster_action(&game, action);
}

WASM_EXPORT("press")
int web_press(int x, int y)
{
    return aster_press(&game, x, y);
}

WASM_EXPORT("frame")
const uint32_t *web_frame(void)
{
    aster_draw(&game, pixels);
    return pixels;
}

WASM_EXPORT("width")
int web_width(void)
{
    return ASTER_WIDTH;
}

WASM_EXPORT("height")
int web_height(void)
{
    return ASTER_HEIGHT;
}

WASM_EXPORT("phase")
int web_phase(void)
{
    return aster_state(&game)[ASTER_PHASE];
}

WASM_EXPORT("sector")
int web_sector(void)
{
    return aster_state(&game)[ASTER_SECTOR];
}

WASM_EXPORT("battery")
int web_battery(void)
{
    return aster_state(&game)[ASTER_BATTERY];
}

WASM_EXPORT("signalsLeft")
int web_signals_left(void)
{
    return aster_state(&game)[ASTER_LEFT];
}
