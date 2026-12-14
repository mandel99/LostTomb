#pragma once

#include "ui/FileSelector.h"
#include "runtime/TextInputState.h"

typedef struct LoadSaveActionsState {
    uint8_t *currentScreen; /* 0x00E38DDA */
    uint8_t *redrawRequested; /* 0x00E38DCA */
    /* Save 0, load 1, delete 2. */
    uint8_t *dialogMode; /* 0x00D3B1C0 */
    uint32_t *returnScreen; /* 0x00D3B1BC */
    /* Cleared only by the load entry 0x00402450. */
    uint32_t *loadLatch; /* 0x006059E8 */
    const uint32_t *buttonParameter; /* 0x00D3B198 */
    /* Native aligned 64-byte buffers, with character views for text input. */
    uint32_t *loadName; /* 0x00E37100 */
    uint32_t *alternateName; /* 0x00E37078 */
    const char *defaultName; /* 0x00E370BC */
    FileSelectorState *selector;
    /* Actual shared returnPressed(E20998), active field and cursor state.
       Fields2/4 must refer to the corresponding actual name buffers. */
    TextInputState *textInput;
} LoadSaveActionsState;

void LoadSaveEnterLoad(LoadSaveActionsState *state);
void LoadSaveEnterSave(LoadSaveActionsState *state);
void LoadSaveEnterDelete(LoadSaveActionsState *state);
void LoadSaveSelectRow(LoadSaveActionsState *state);
