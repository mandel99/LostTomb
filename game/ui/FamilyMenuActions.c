#include "ui/FamilyMenuActions.h"
#include "ui/WindowIds.h"

#include <string.h>

void FamilyOpenNameChoices(FamilyMenuState *state)
{
    state->currentScreen = 0x51;
    state->redrawRequested = 1;
}

void FamilyCloseNameChoices(FamilyMenuState *state)
{
    state->textEditState = 0;
    state->currentScreen = 0x36;
    state->redrawRequested = 1;
}

/* Complete typed C translation of native callback 0x0040C830. */
void FamilyChooseName(FamilyMenuState *state)
{
    const char *name;

    state->selectText(state->userData, 197, (int32_t)state->selectedRow);
    name = *state->currentText;
    memcpy(state->familyName, name, strlen(name) + 1u);
    state->prepareTextEditor(state->userData, 1);
    state->prepareTextCursor(state->userData);
    state->prepareTextSelection(state->userData);
    state->highlightedRow = state->selectedRow;
}

/* Complete typed C translation of native callback 0x00516C10. */
void FamilyBeginNew(FamilyMenuState *state)
{
    memset(state->familyName, 0, sizeof(state->familyName));
    state->currentScreen = 0x36;
    state->textEditState = 0;
    state->prepareTextEditor(state->userData, 1);
    state->prepareTextCursor(state->userData);
    state->prepareTextSelection(state->userData);
    state->inputWindow = WindowPlayerSelection;
    state->redrawRequested = 1;
}

/* Complete typed C translation of native callback 0x00516C60. */
void FamilyRequestDelete(FamilyMenuState *state)
{
    state->showDialog(state->userData, 0x5a,
        FamilyDialogDeleteDynasty, 2);
}
