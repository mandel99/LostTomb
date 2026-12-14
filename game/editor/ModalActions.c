#include "editor/ModalActions.h"

#include <stddef.h>

static void OpenNumber(EditorModalState *state, int32_t *target)
{
    state->openNumber(state->userData,
        (int32_t)(state->windowX + 0x8cu),
        (int32_t)(state->windowY + 0x38u), 4, 0, 0, target, 0);
    state->redrawRequested = 1;
}

void EditorOpenFirstNumber(EditorModalState *state)
{
    OpenNumber(state, &state->firstNumber);
}

void EditorOpenSecondNumber(EditorModalState *state)
{
    OpenNumber(state, &state->secondNumber);
}

void EditorOpenThirdNumber(EditorModalState *state)
{
    OpenNumber(state, &state->thirdNumber);
}

void EditorOpenWordSelection(EditorModalState *state)
{
    const SelectionPopupRequest request = {
        20, 40, 12, 37, 0, NULL, &state->wordChoice, NULL,
        0, 2, 0, 0, 0, -1, 0
    };
    state->openSelection(state->userData, request);
    state->redrawRequested = 1;
}

uint32_t EditorApplyPalette(EditorModalState *state,
    uint8_t palette)
{
    state->palette = palette;
    state->revalidateWater(state->userData);
    state->refreshTiles(state->userData);
    return 0;
}

void EditorCyclePalette(EditorModalState *state)
{
    uint8_t next = (uint8_t)(state->palette + 1u);
    state->palette = next;
    if (next >= 3u) state->palette = 0;
    const uint8_t palette = state->palette;
    state->floodRevalidation = 1;
    (void)EditorApplyPalette(state, palette);
    state->redrawRequested = 1;
}

void EditorToggleOption(EditorModalState *state)
{
    const uint8_t previous = state->optionEnabled;
    state->redrawRequested = 1;
    state->optionEnabled = previous != 1u ? 1u : 0u;
}
