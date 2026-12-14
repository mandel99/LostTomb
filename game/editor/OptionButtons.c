#include "editor/OptionButtons.h"

#include <stddef.h>

enum { InputX = 300, InputY = 200, SelectionY = 100 };

static void Redraw(EditorOptionState *state)
{
    state->redrawRequested = 1;
}

static void EditDword(EditorOptionState *state, int32_t *target)
{
    EditorNumericShow(state->numericDialog, InputX, InputY,
        EditorNumericInt32, 0, 0, target,
        EditorNumericPlain);
    Redraw(state);
}

void EditorOptionToggleCheckbox(EditorOptionState *state)
{
    Redraw(state);
    state->checkbox = (uint16_t)(state->checkbox == 0u);
}

void EditorOptionEditByte(EditorOptionState *state)
{
    EditorNumericShow(state->numericDialog, InputX, InputY,
        EditorNumericInt8, &state->byteValue, 0, 0,
        EditorNumericPlain);
    Redraw(state);
}

void EditorOptionEditDword(EditorOptionState *state)
{
    EditDword(state, &state->dwordValue);
}

void EditorOptionChooseValue(EditorOptionState *state)
{
    const SelectionPopupRequest request = {
        InputX, SelectionY, 20, 29, 0, NULL, NULL, &state->selectionValue,
        0, 4, 0, 0, 0, -1, 0
    };
    state->openSelection(state->userData, request);
    Redraw(state);
}

void EditorOptionToggleIndexed(EditorOptionState *state)
{
    const int32_t parameter = state->buttonParameter;
    Redraw(state);
    uint8_t *value = &state->toggleFlags[parameter];
    *value = (uint8_t)(*value == 0u);
}

void EditorOptionEditIndexed(EditorOptionState *state)
{
    EditDword(state, &state->indexedValues[state->buttonParameter]);
}

void EditorOptionToggleFirst(EditorOptionState *state)
{
    if (state->exclusiveFirst != 0) {
        state->exclusiveFirst = 0;
        Redraw(state);
        return;
    }
    state->exclusiveSecond = 0;
    state->exclusiveFirst = 1;
    Redraw(state);
}

void EditorOptionEditFirst(EditorOptionState *state)
{
    EditDword(state, &state->exclusiveFirstValue);
}

void EditorOptionToggleSecond(EditorOptionState *state)
{
    if (state->exclusiveSecond != 0) {
        state->exclusiveSecond = 0;
        Redraw(state);
        return;
    }
    state->exclusiveFirst = 0;
    state->exclusiveSecond = 1;
    Redraw(state);
}

void EditorOptionEditSecond(EditorOptionState *state)
{
    EditDword(state, &state->exclusiveSecondValue);
}

void EditorOptionToggleEnabled(EditorOptionState *state)
{
    state->enabled = state->enabled == 0 ? 1 : 0;
    Redraw(state);
}

void EditorOptionEditEnabled(EditorOptionState *state)
{
    EditDword(state, &state->enabledValue);
}
