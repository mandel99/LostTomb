#include "editor/MonumentButtons.h"
#include "runtime/DisplayModeIds.h"

enum {
    ScreenEditorMonuments = 0x4b,
    MonumentKindPyramidFamily = 1,
    MonumentKindOther = 2,
    MonumentSubkindSphinx = 1,
    MonumentSubkindMausoleum = 4,
    MonumentSubkindLighthouse = 5,
    MonumentEraCount = 5,
    MonumentNamesGroup = 198,
    MonumentErasGroup = 311
};

static void ListPosition(int32_t displayMode, int32_t *x, int32_t *y)
{
    if (displayMode == DisplayMode640x480) {
        *x = 110;
        *y = 140;
    } else if (displayMode == DisplayMode800x600) {
        *x = 190;
        *y = 200;
    } else {
        *x = 302;
        *y = 284;
    }
}

static int32_t ChoiceBlocked(const EditorMonumentDefinition *defs,
    const EditorMonumentDefinition *definition, int32_t otherId)
{
    const EditorMonumentDefinition *const other = &defs[otherId];
    if (other->kind != definition->kind) return 0;
    const int32_t oneKindOnly =
        other->kind == MonumentKindPyramidFamily ||
        (other->kind == MonumentKindOther &&
            other->subkind < MonumentSubkindLighthouse);
    if (oneKindOnly && other->subkind != definition->subkind) return 1;
    return other->kind == MonumentKindOther &&
        (other->subkind == MonumentSubkindSphinx ||
         other->subkind == MonumentSubkindMausoleum);
}

void EditorOpenMonuments(EditorMonumentState *state)
{
    *state->currentScreen = ScreenEditorMonuments;
    *state->redrawRequested = 1;
}

void EditorSelectMonument(EditorMonumentState *state,
    const EditorMonumentOperations *operations)
{
    const int16_t savedIds[3] = {
        state->monumentDefinitionIds[0],
        state->monumentDefinitionIds[1],
        state->monumentDefinitionIds[2]
    };
    int32_t count = 1;
    state->selectItems[0] = 0;
    for (int32_t id = 1; id < state->definitionCount; ++id) {
        const EditorMonumentDefinition *const definition =
            &state->definitions[id];
        if ((uint8_t)operations->goodsAvailable(operations->userData, id) == 0 ||
            (uint8_t)operations->definitionAllowed(operations->userData,
                *state->animationSet, definition) == 0) {
            continue;
        }
        const int32_t parameter = state->buttonParameter;
        const int32_t otherA = savedIds[parameter == 0 ? 1 : 0];
        /* The native compares the parameter with 0 and 1 only; every other
         * value, not just 2, checks slots 0 and 1. */
        const int32_t otherB =
            savedIds[parameter == 0 || parameter == 1 ? 2 : 1];
        const int32_t checkOtherSlots = !(
            definition->kind == MonumentKindOther &&
            definition->subkind >= MonumentSubkindLighthouse);
        if (checkOtherSlots &&
            (ChoiceBlocked(state->definitions, definition, otherA) ||
             ChoiceBlocked(state->definitions, definition, otherB))) {
            continue;
        }
        state->selectItems[count++] = id;
    }

    int32_t x;
    int32_t y;
    ListPosition(state->displayMode, &x, &y);
    operations->openList(operations->userData, x, y, count,
        MonumentNamesGroup,
        state->monumentDefinitionIds + state->buttonParameter,
        EditorTargetInt16, 1, 1, (count + 1) / 2);
}

void EditorSetMonumentEra(EditorMonumentState *state,
    const EditorMonumentOperations *operations)
{
    int32_t x;
    int32_t y;
    ListPosition(state->displayMode, &x, &y);
    operations->openList(operations->userData, x, y,
        MonumentEraCount, MonumentErasGroup, state->animationSet,
        EditorTargetInt8, 0, 0, 3);
}

void EditorEditBurialProvision(
    EditorMonumentState *state,
    const EditorMonumentOperations *operations)
{
    const int32_t monument = state->buttonParameter;
    if ((uint8_t)operations->resourceAvailable(
            operations->userData, monument) == 0) {
        operations->showPopup(operations->userData, 28);
        *state->redrawRequested = 1;
        return;
    }
    if (operations->provisionKindCount(
            operations->userData, monument) >= 5) {
        operations->showPopup(operations->userData, 26);
        *state->redrawRequested = 1;
        return;
    }
    operations->openNumericInput(operations->userData, 300, 200, 4,
        &state->provisionsNeeded[monument]);
    *state->redrawRequested = 1;
}
