#include "editor/SelectList.h"
#include "commerce/ResourceIds.h"

#include <stddef.h>

_Static_assert(sizeof(EditorSelectButton) == 0x1c &&
    offsetof(EditorSelectButton, leftAction) == 8 &&
    offsetof(EditorSelectButton, activated) == 0x10 &&
    offsetof(EditorSelectButton, parameter) == 0x14,
    "native editor select-list button layout");

/* Complete C translation of Pharaoh.exe 0x00403C00. */
void EditorSelectListOpen(const EditorSelectListState *state,
    int32_t x, int32_t y, int32_t count, int32_t group,
    int32_t textBase, uint8_t *target8, int16_t *target16,
    int32_t *target32, int32_t use, int32_t targetKind,
    uint8_t keepItems, EditorSelectAction *onChoose,
    uint8_t inEditor, int32_t rows, int32_t heading)
{
    int32_t index;
    if (count > EditorSelectListCapacity)
        count = EditorSelectListCapacity;
    if (rows < 1) rows = 26;

    *state->x = x;
    *state->y = y;
    *state->target32 = target32;
    *state->target8 = target8;
    *state->target16 = target16;
    *state->languageGroup = group;
    *state->targetKind = targetKind;
    *state->use = use;
    *state->textBase = textBase;
    *state->heading = (uint8_t)heading;
    *state->onChoose = onChoose;
    *state->count = count;
    *state->rows = rows;
    *state->columns = (count + rows - 1) / rows;

    if (keepItems == 0) {
        for (index = 0; index < count; ++index) state->items[index] = index;
    }
    *state->windowRefreshInterval = 20;
    *state->previousWindow = *state->currentWindow;
    *state->currentWindow = inEditor != 0 ? 0x48 : 0x0f;

    for (index = 0; index < count; ++index) {
        EditorSelectButton *button = &state->buttons[index];
        const int32_t columnX = (index / rows) * 200;
        const int32_t rowY = (index % rows) * 20;
        button->left = (int16_t)(columnX + 5);
        button->top = (int16_t)(rowY + 14);
        button->right = (int16_t)(columnX + 201);
        button->bottom = (int16_t)(rowY + 32);
        button->leftAction = state->selectAction;
        button->rightAction = state->noAction;
        button->activated = 0;
        button->unknown11 = 0;
        button->unknown12 = 0;
        button->trigger = 3;
        button->parameter = index;
        button->parameter2 = 0;
        button->parameter3 = 0;
    }
}

/* ---- 0x00403950 ------------------------------------------------------ */
#include "commerce/EmpireQueries.h"

enum {
    SelectTargetByte = 1, SelectTargetWord = 2, SelectTargetText = 4,
    SelectUseNewMap = 2, LargestMapSize = 5,
    EmpireEditorWarningWindow = 0x47, /* right click returns to 0x15 */
    EmpireEditorFoodList = 0x48,      /* the list drawn as 0x0F */
    FoodResourceLast = 8, FoodKindLimit = 4,
    WarningFoodKinds = 0x45, WarningMeatNeedsStraw = 0x46,
    SoldSlotsScanned = 14, OtherCitySlotsScanned = 8,
    ChooseRefreshInterval = 20
};

static void ChooseWarning(const EditorSelectChooseState *s,
    const EditorSelectChooseOperations *o, int32_t text)
{
    *s->currentWindow = EmpireEditorWarningWindow;
    o->warning(o->userData, text);
}

/* The record's resource slots from its first, as the native scans them
   (fourteen for a selling city, eight for the others). */
static uint8_t ChosenSlotBefore(const EmpireObjectRecord *record,
    const uint8_t *target, int32_t slots)
{
    uint8_t before = 0;
    for (int32_t i = 0; i < slots; ++i)
        if (target == &record->soldResources[i]) before = record->soldResources[i];
    return before;
}

/* Returns 0 when a warning replaced the choice. */
static int32_t ChooseFood(const EditorSelectChooseState *s,
    const EditorSelectChooseOperations *o)
{
    const EmpireObjectRecord *const record = &s->objects[*s->selectedObject];
    uint8_t *const target = *s->target8;
    const int32_t value = s->items[*s->buttonParameter];
    if (value <= 0 || value > FoodResourceLast) {
        *target = (uint8_t)s->items[*s->buttonParameter];
        return 1;
    }
    if (record->cityType != EmpireCityOurs) {
        const uint8_t before = ChosenSlotBefore(record, target, OtherCitySlotsScanned);
        *target = 0;
        const int32_t kinds = o->countFoodKinds(o->userData);
        if (kinds > FoodKindLimit || (kinds == FoodKindLimit &&
                o->resourceAvailable(o->userData, s->items[*s->buttonParameter]) == 0)) {
            **s->target8 = before;
            ChooseWarning(s, o, WarningFoodKinds);
            return 0;
        }
        **s->target8 = (uint8_t)s->items[*s->buttonParameter];
        return 1;
    }
    const uint8_t before = ChosenSlotBefore(record, target, SoldSlotsScanned);
    *target = 0;
    if (o->countFoodKinds(o->userData) == FoodKindLimit &&
            o->resourceAvailable(o->userData, s->items[*s->buttonParameter]) == 0) {
        **s->target8 = before;
        ChooseWarning(s, o, WarningFoodKinds);
        return 0;
    }
    if (s->items[*s->buttonParameter] == Meat &&
            o->resourceAvailable(o->userData, Straw) == 0) {
        ChooseWarning(s, o, WarningMeatNeedsStraw);
        return 0;
    }
    **s->target8 = (uint8_t)s->items[*s->buttonParameter];
    return 1;
}

void EditorSelectListChoose(const EditorSelectChooseState *s,
    const EditorSelectChooseOperations *o)
{
    const int32_t parameter = *s->buttonParameter;
    if (*s->heading != 0 && (parameter == 0 || parameter == *s->rows)) return;
    if (*s->hasFooter != 0) *s->hasFooter = 0;
    const int32_t kind = *s->targetKind;
    if (kind == SelectTargetByte) {
        if (*s->currentWindow == EmpireEditorFoodList) {
            if (ChooseFood(s, o) == 0) return;
        } else {
            **s->target8 = (uint8_t)s->items[parameter];
        }
    } else if (kind == SelectTargetWord) {
        **s->target16 = (int16_t)s->items[parameter];
    } else if (kind == SelectTargetText) {
        **s->target32 = s->items[parameter] + *s->textBase;
    }
    if (*s->use == SelectUseNewMap && *s->newMapSize <= LargestMapSize) {
        o->mapReset(o->userData, *s->newMapSize);
        if (*s->editorFlag == 1) {
            o->recordPoolClear(o->userData);
            o->walkersReset(o->userData);
        }
    }
    *s->currentWindow = (uint8_t)*s->previousWindow;
    *s->windowRefreshInterval = ChooseRefreshInterval;
    *s->redraw = 1;
    if (*s->onChoose != NULL) {
        (*s->onChoose)();
        *s->onChoose = NULL;
    }
}
