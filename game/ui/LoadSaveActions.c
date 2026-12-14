#include "ui/LoadSaveActions.h"
#include "ui/PlayerSelection.h"
#include "core/MemoryFill.h"

#include <string.h>

static void CopyNativeString(char *destination, const char *source)
{
    memcpy(destination, source, strlen(source) + 1u);
}

static void EnterDialog(LoadSaveActionsState *state, uint8_t mode)
{
    char pattern[260];
    CopyNativeString(pattern, PlayerDirectoryPath(
        state->selector->familyDirectory, state->selector->playerName));
    CopyNativeString(pattern + strlen(pattern), "\\*.sav");
    /* 004CDFF0 ignores the supplied pattern; it rebuilds it and publishes
       the native family-directory output again before scanning. */
    FileSelectorInitialize(state->selector, 0);
    *state->textInput->returnPressed = 0;
    *state->currentScreen = 13;
    *state->returnScreen = 1;
    *state->dialogMode = mode;
    MemoryFillBytes(state->loadName, 64, 0);
    CopyNativeString((char *)state->loadName, state->defaultName);
    TextInputActivate(state->textInput, 2);
    KeyboardHome(state->textInput);
    KeyboardEnd(state->textInput);
    *state->redrawRequested = 1;
}

void LoadSaveEnterLoad(LoadSaveActionsState *state)
{
    *state->loadLatch = 0;
    EnterDialog(state, 1);
}

void LoadSaveEnterSave(LoadSaveActionsState *state)
{
    EnterDialog(state, 0);
}

void LoadSaveEnterDelete(LoadSaveActionsState *state)
{
    EnterDialog(state, 2);
}

void LoadSaveSelectRow(LoadSaveActionsState *state)
{
    char *destination;
    const char *name;
    const uint32_t selected = *state->buttonParameter;
    const int32_t row = selected <= INT32_MAX ? (int32_t)selected :
        (int32_t)((int64_t)selected - INT64_C(0x100000000));
    if (row >= *state->selector->fileCount) return;
    *state->selector->selectedFile = selected;
    uint32_t *const words = *state->currentScreen == 13 ?
        state->loadName : state->alternateName;
    destination = (char *)words;
    MemoryFillBytes(words, 64, 0);
    const uint32_t bits = *state->selector->selectedFile +
        *state->selector->firstVisible;
    const int32_t index = bits <= INT32_MAX ? (int32_t)bits :
        (int32_t)((int64_t)bits - INT64_C(0x100000000));
    name = FileListName(state->selector->files, index);
    CopyNativeString(destination, name);
    TextInputActivate(state->textInput,
        *state->currentScreen == 13 ? 2 : 4);
    KeyboardHome(state->textInput);
    KeyboardEnd(state->textInput);
    *state->selector->selectionActive = 0;
}
