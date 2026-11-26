#include "ui.h"

typedef struct {
    int x, y, w, h;
} Rect;

typedef struct {
    Rect rect;
    int32_t action;
} Direction;

enum { BOARD_X = 20, BOARD_Y = 108, TILE = 28, BOARD_BOTTOM = BOARD_Y + ASTER_ROWS * TILE };

static const Rect menu_button = {86, 245, 148, 32};
static const Rect reset_button = {185, 396, 115, 39};
static const Direction directions[] = {
    {{74, 351, 43, 38}, ASTER_ACT_UP},
    {{22, 396, 43, 39}, ASTER_ACT_LEFT},
    {{74, 396, 43, 39}, ASTER_ACT_DOWN},
    {{126, 396, 43, 39}, ASTER_ACT_RIGHT},
};

#define INK    UINT32_C(0xff0a1220)
#define PANEL  UINT32_C(0xff111e30)
#define EDGE   UINT32_C(0xff314764)
#define MUTED  UINT32_C(0xff8aacc5)
#define PAPER  UINT32_C(0xffeef6f5)
#define MINT   UINT32_C(0xff6ee8c6)
#define AMBER  UINT32_C(0xffffcc67)
#define CORAL  UINT32_C(0xffff8979)

static const uint8_t letters[26][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,2,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
};

static const uint8_t digits[10][7] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14},
};

static void fill(uint32_t *pixels, int x, int y, int w, int h, uint32_t color)
{
    for (int row = y; row < y + h; ++row) {
        uint32_t *dst = pixels + row * ASTER_WIDTH + x;
        for (int col = 0; col < w; ++col) {
            dst[col] = color;
        }
    }
}

static void text(uint32_t *pixels, int x, int y, int scale, uint32_t color, const char *line)
{
    while (*line) {
        char ch = *line++;
        const uint8_t *glyph = 0;
        if (ch >= 'A' && ch <= 'Z') {
            glyph = letters[ch - 'A'];
        } else if (ch >= '0' && ch <= '9') {
            glyph = digits[ch - '0'];
        }
        if (glyph) {
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (glyph[row] & (16u >> col)) {
                        fill(pixels, x + col * scale, y + row * scale, scale, scale, color);
                    }
                }
            }
        }
        x += 6 * scale;
    }
}

static void centered(uint32_t *pixels, int center, int y, int scale, uint32_t color, const char *line)
{
    int length = 0;
    for (const char *ch = line; *ch; ++ch) {
        ++length;
    }
    text(pixels, center - ((length * 6 - 1) * scale) / 2, y, scale, color, line);
}

static void box(uint32_t *pixels, Rect r, uint32_t border, uint32_t inner)
{
    fill(pixels, r.x, r.y, r.w, r.h, border);
    fill(pixels, r.x + 1, r.y + 1, r.w - 2, r.h - 2, inner);
}

static bool contains(Rect r, int x, int y)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

static void draw_header(uint32_t *pixels, const int32_t *state)
{
    text(pixels, 20, 19, 3, PAPER, "ASTER RELAY");
    for (int bar = 0; bar < 3; ++bar) {
        int h = 5 + bar * 5;
        fill(pixels, 274 + bar * 9, 39 - h, 5, h, MINT);
    }

    char sector[] = "SECTOR 1 OF 3";
    sector[7] = (char)('0' + state[ASTER_SECTOR]);
    sector[12] = (char)('0' + ASTER_LAST_SECTOR);
    text(pixels, 21, 48, 1, MUTED, sector);
    fill(pixels, 20, 61, 280, 1, EDGE);

    box(pixels, (Rect){20, 69, 136, 30}, EDGE, PANEL);
    text(pixels, 28, 76, 1, MUTED, "CHARGE");
    int charge = state[ASTER_BATTERY];
    char number[] = {(char)('0' + charge / 10), (char)('0' + charge % 10), '\0'};
    uint32_t power = charge < 8 ? CORAL : MINT;
    text(pixels, 136, 76, 1, power, number);
    int bars = (charge * 16 + state[ASTER_CAPACITY] - 1) / state[ASTER_CAPACITY];
    for (int bar = 0; bar < 16; ++bar) {
        fill(pixels, 28 + bar * 7, 88, 5, 4, bar < bars ? power : EDGE);
    }

    box(pixels, (Rect){164, 69, 136, 30}, EDGE, PANEL);
    text(pixels, 172, 80, 1, MUTED, "SIGNALS");
    int collected = state[ASTER_TOTAL] - state[ASTER_LEFT];
    for (int signal = 0; signal < state[ASTER_TOTAL]; ++signal) {
        box(pixels, (Rect){264 + signal * 10, 80, 6, 8}, AMBER,
            signal < collected ? AMBER : PANEL);
    }
}

static void draw_tile(uint32_t *pixels, int x, int y, int tile, bool open, bool alternate)
{
    uint32_t tile_color = alternate ? UINT32_C(0xff1a2c43) : UINT32_C(0xff18273c);
    fill(pixels, x, y, TILE - 1, TILE - 1, tile_color);
    switch (tile) {
    case ASTER_TILE_WALL:
        fill(pixels, x, y, 27, 27, UINT32_C(0xff243c55));
        fill(pixels, x + 1, y + 1, 25, 2, UINT32_C(0xff4a627d));
        fill(pixels, x + 1, y + 23, 25, 3, UINT32_C(0xff15283b));
        fill(pixels, x + 5, y + 8, 17, 9, UINT32_C(0xff2b4662));
        fill(pixels, x + 7, y + 11, 3, 3, EDGE);
        fill(pixels, x + 17, y + 11, 3, 3, EDGE);
        break;
    case ASTER_TILE_SIGNAL:
        fill(pixels, x + 7, y + 7, 13, 13, UINT32_C(0xff4f433e));
        fill(pixels, x + 11, y + 5, 5, 17, AMBER);
        fill(pixels, x + 8, y + 9, 11, 9, AMBER);
        fill(pixels, x + 12, y + 10, 3, 5, PAPER);
        break;
    case ASTER_TILE_HAZARD:
        fill(pixels, x + 2, y + 2, 23, 23, UINT32_C(0xff55323f));
        for (int stripe = 0; stripe < 3; ++stripe) {
            int offset = stripe * 5;
            fill(pixels, x + 5 + offset, y + 17, 3, 4, CORAL);
            fill(pixels, x + 8 + offset, y + 13, 3, 4, CORAL);
            fill(pixels, x + 11 + offset, y + 9, 3, 4, CORAL);
        }
        break;
    case ASTER_TILE_GATE: {
        uint32_t light = open ? MINT : UINT32_C(0xffa690cf);
        fill(pixels, x + 3, y + 3, 21, 21, open ? UINT32_C(0xff1c504c) : UINT32_C(0xff3a3654));
        fill(pixels, x + 6, y + 6, 15, 3, light);
        fill(pixels, x + 6, y + 9, 3, 13, light);
        fill(pixels, x + 18, y + 9, 3, 13, light);
        if (!open) {
            fill(pixels, x + 10, y + 13, 7, 4, light);
        }
        break;
    }
    default:
        fill(pixels, x + 13, y + 13, 1, 1, EDGE);
        break;
    }
}

static void draw_robot(uint32_t *pixels, int x, int y)
{
    fill(pixels, x + 5, y + 21, 17, 3, INK);
    fill(pixels, x + 12, y + 3, 3, 5, AMBER);
    fill(pixels, x + 6, y + 7, 15, 13, MINT);
    fill(pixels, x + 8, y + 9, 11, 6, INK);
    fill(pixels, x + 10, y + 10, 2, 3, PAPER);
    fill(pixels, x + 15, y + 10, 2, 3, PAPER);
    fill(pixels, x + 7, y + 20, 4, 2, MINT);
    fill(pixels, x + 16, y + 20, 4, 2, MINT);
}

static void draw_board(uint32_t *pixels, const int32_t *state)
{
    box(pixels, (Rect){18, 106, 284, ASTER_ROWS * TILE + 4}, EDGE, INK);
    for (int row = 0; row < ASTER_ROWS; ++row) {
        for (int col = 0; col < ASTER_COLS; ++col) {
            draw_tile(pixels, BOARD_X + col * TILE, BOARD_Y + row * TILE,
                      state[row * ASTER_COLS + col], state[ASTER_LEFT] == 0,
                      (row + col) % 2 == 0);
        }
    }
    draw_robot(pixels, BOARD_X + (int)state[ASTER_X] * TILE,
               BOARD_Y + (int)state[ASTER_Y] * TILE);
}

static void arrow(uint32_t *pixels, Rect button, int32_t dir, uint32_t color)
{
    int x = button.x + button.w / 2;
    int y = button.y + button.h / 2;
    for (int step = 0; step < 6; ++step) {
        switch (dir) {
        case ASTER_ACT_UP:
            fill(pixels, x - step, y - 4 + step, 2 * step + 1, 1, color);
            break;
        case ASTER_ACT_DOWN:
            fill(pixels, x - step, y + 4 - step, 2 * step + 1, 1, color);
            break;
        case ASTER_ACT_LEFT:
            fill(pixels, x - 4 + step, y - step, 1, 2 * step + 1, color);
            break;
        case ASTER_ACT_RIGHT:
            fill(pixels, x + 4 - step, y - step, 1, 2 * step + 1, color);
            break;
        }
    }
}

static void draw_controls(uint32_t *pixels, const int32_t *state)
{
    bool playing = state[ASTER_PHASE] == ASTER_PLAY;
    for (unsigned i = 0; i < sizeof directions / sizeof directions[0]; ++i) {
        box(pixels, directions[i].rect, EDGE, PANEL);
        arrow(pixels, directions[i].rect, directions[i].action, playing ? PAPER : MUTED);
    }

    if (playing) {
        centered(pixels, 242, 358, 1, state[ASTER_LEFT] ? AMBER : MINT,
                 state[ASTER_LEFT] ? "COLLECT SIGNALS" : "UPLINK OPEN");
        centered(pixels, 242, 372, 1, MUTED,
                 state[ASTER_LEFT] ? "AVOID RED TILES" : "REACH THE EXIT");
    }
    bool can_reset = state[ASTER_PHASE] != ASTER_TITLE && state[ASTER_PHASE] != ASTER_WON;
    box(pixels, reset_button, EDGE, PANEL);
    centered(pixels, 243, 412, 1, can_reset ? PAPER : MUTED, "RESET  R");
    fill(pixels, 20, 447, 280, 1, EDGE);
    if (playing) {
        centered(pixels, 160, 452, 1, MUTED, "ARROWS  WASD  TAP");
    }
}

static void draw_menu(uint32_t *pixels, int phase)
{
    const char *title = "WAKE THE RELAY";
    const char *detail = "COLLECT SIGNALS THEN REACH THE UPLINK";
    const char *button = "START";
    uint32_t accent = MINT;
    switch (phase) {
    case ASTER_CLEARED:
        title = "SECTOR CLEAR";
        detail = "SIGNALS SENT TO THE RELAY";
        button = "CONTINUE";
        break;
    case ASTER_EMPTY:
        title = "OUT OF POWER";
        detail = "FIND A SHORTER ROUTE";
        button = "RETRY";
        accent = CORAL;
        break;
    case ASTER_SHORT_CIRCUIT:
        title = "SHORT CIRCUIT";
        detail = "STAY CLEAR OF RED TILES";
        button = "RETRY";
        accent = CORAL;
        break;
    case ASTER_WON:
        title = "RELAY ONLINE";
        detail = "ALL THREE SECTORS CONNECTED";
        button = "PLAY AGAIN";
        break;
    }

    fill(pixels, 36, 166, 248, 128, INK);
    box(pixels, (Rect){32, 162, 256, 128}, EDGE, PANEL);
    fill(pixels, 32, 162, 256, 2, accent);
    centered(pixels, 160, 182, 2, PAPER, title);
    centered(pixels, 160, 213, 1, MUTED, detail);
    box(pixels, menu_button, accent, accent);
    centered(pixels, 160, 254, 2, INK, button);
}

void aster_draw(const AsterGame *game, uint32_t *pixels)
{
    const int32_t *state = aster_state(game);
    fill(pixels, 0, 0, ASTER_WIDTH, ASTER_HEIGHT, INK);
    draw_header(pixels, state);
    draw_board(pixels, state);
    draw_controls(pixels, state);
    if (state[ASTER_PHASE] != ASTER_PLAY) {
        draw_menu(pixels, (int)state[ASTER_PHASE]);
    }
}

bool aster_press(AsterGame *game, int x, int y)
{
    const int32_t *state = aster_state(game);
    if (contains(reset_button, x, y) && state[ASTER_PHASE] != ASTER_TITLE &&
        state[ASTER_PHASE] != ASTER_WON) {
        return aster_action(game, ASTER_ACT_RESET);
    }
    if (state[ASTER_PHASE] != ASTER_PLAY) {
        return contains(menu_button, x, y) && aster_action(game, ASTER_ACT_ACCEPT);
    }
    for (unsigned i = 0; i < sizeof directions / sizeof directions[0]; ++i) {
        if (contains(directions[i].rect, x, y)) {
            return aster_action(game, directions[i].action);
        }
    }
    if (!contains((Rect){BOARD_X, BOARD_Y, ASTER_COLS * TILE, BOARD_BOTTOM - BOARD_Y}, x, y)) {
        return false;
    }
    int dx = (x - BOARD_X) / TILE - state[ASTER_X];
    int dy = (y - BOARD_Y) / TILE - state[ASTER_Y];
    if (dx == 0 && dy == -1) return aster_action(game, ASTER_ACT_UP);
    if (dx == -1 && dy == 0) return aster_action(game, ASTER_ACT_LEFT);
    if (dx == 0 && dy == 1) return aster_action(game, ASTER_ACT_DOWN);
    if (dx == 1 && dy == 0) return aster_action(game, ASTER_ACT_RIGHT);
    return false;
}
