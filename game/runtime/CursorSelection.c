#include "runtime/CursorSelection.h"

static const ApplicationCursor nativeCursorBySelector[
    CursorSelectorCount] = {
    ApplicationCursorDefault,
    ApplicationCursorPersonDirection,
    ApplicationCursorClearLand,
    ApplicationCursorBoat,
    ApplicationCursorBoatFigureA,
    ApplicationCursorBoatFigureB,
    ApplicationCursorBoatDownA,
    ApplicationCursorBoatDownB,
    ApplicationCursorSword,
    ApplicationCursorBow,
    ApplicationCursorCart,
    ApplicationCursorParticlesA,
    ApplicationCursorParticlesB,
    ApplicationCursorParticlesC,
    ApplicationCursorParticlesD,
    ApplicationCursorCombat,
    ApplicationCursorBoatHorizontal,
    ApplicationCursorBoatRight,
    ApplicationCursorBoatBrush
};

void CursorSelect(
    ApplicationWindowState *state,
    const CursorSelectionOperations *operations,
    uint32_t selector)
{
    const uint32_t selection = selector < CursorSelectorCount ?
        selector : CursorSelectorSlot00;
    const ApplicationCursor cursorKind =
        nativeCursorBySelector[selection];

    state->currentCursor = state->cursors[cursorKind];
    (void)operations->setCursor(operations->context,
        state->currentCursor);
}
