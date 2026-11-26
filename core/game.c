#include "game.h"

_Static_assert(ASTER_GRID_END == ASTER_COLS * ASTER_ROWS, "map size");
_Static_assert(ASTER_GRID_END == ASTER_X && ASTER_ACTION < VM_CELLS, "RAM layout");

bool aster_init(AsterGame *game)
{
    vm_reset(&game->vm);
    return vm_run(&game->vm, &aster_program, ASTER_ENTRY_BOOT);
}

bool aster_action(AsterGame *game, int32_t action)
{
    if (action < ASTER_ACT_UP || action > ASTER_ACT_RESET) {
        return false;
    }
    game->vm.cells[ASTER_ACTION] = action;
    return vm_run(&game->vm, &aster_program, ASTER_ENTRY_ACTION);
}

const int32_t *aster_state(const AsterGame *game)
{
    return game->vm.cells;
}
